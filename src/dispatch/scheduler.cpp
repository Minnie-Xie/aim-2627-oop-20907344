#include "dispatch/scheduler.hpp"

#include <cctype>
#include <stdexcept>
#include <utility>

namespace dispatch {
namespace {

bool has_surrounding_whitespace(const std::string& value) {
    const auto is_space = [](unsigned char ch) { return std::isspace(ch) != 0; };
    return !value.empty() &&
           (is_space(static_cast<unsigned char>(value.front())) ||
            is_space(static_cast<unsigned char>(value.back())));
}

bool valid_identifier(const std::string& value) {
    return !value.empty() && !has_surrounding_whitespace(value);
}

}  // namespace

Scheduler::Scheduler(warehouse::Inventory& inventory,
                     std::unique_ptr<DispatchPolicy> policy,
                     audit::Trace& trace)
    : inventory_(inventory), policy_(std::move(policy)), trace_(trace) {
    if (!policy_) {
        throw std::invalid_argument("dispatch policy cannot be null");
    }
}

DispatchDecision Scheduler::submit(const warehouse::Order& order) {
    // 校验全部在改动状态之前完成，失败路径不留任何副作用。
    if (!valid_identifier(order.id)) {
        return {false, order.id, std::string{}, "invalid order id"};
    }
    if (!valid_identifier(order.sku)) {
        return {false, order.id, std::string{}, "invalid sku"};
    }
    if (order.quantity <= 0) {
        return {false, order.id, std::string{}, "quantity must be positive"};
    }

    const auto candidates = inventory_.available_for(order);
    if (candidates.empty()) {
        return {false, order.id, std::string{}, "no candidate station"};
    }

    const auto selected = policy_->select(order, candidates);
    if (!selected.has_value()) {
        return {false, order.id, std::string{}, "policy selected no station"};
    }

    // 策略只做选择；扣减与占用必须在这里一次性完成。
    if (!inventory_.reserve(order, *selected)) {
        return {false, order.id, std::string{}, "reservation failed"};
    }

    trace_.append("DISPATCH " + order.id + " " + *selected);
    return {true, order.id, *selected, "dispatched"};
}

std::vector<DispatchDecision> Scheduler::submit_all(
    const std::vector<warehouse::Order>& orders) {
    std::vector<DispatchDecision> decisions;
    decisions.reserve(orders.size());
    for (const auto& order : orders) {
        decisions.push_back(submit(order));
    }
    return decisions;
}

bool Scheduler::complete(const std::string& station_id,
                         const std::string& order_id,
                         std::string& failure_reason) {
    failure_reason.clear();

    const auto current = inventory_.station(station_id);
    if (!current.has_value()) {
        failure_reason = "station not found";
        return false;
    }
    if (current->robot_state != warehouse::RobotState::busy) {
        failure_reason = "station is idle";
        return false;
    }
    if (current->current_order_id != order_id) {
        failure_reason = "order does not match station";
        return false;
    }
    if (!inventory_.finish(station_id, order_id)) {
        failure_reason = "completion failed";
        return false;
    }

    trace_.append("COMPLETE " + order_id + " " + station_id);
    return true;
}

const warehouse::Inventory& Scheduler::inventory() const { return inventory_; }

const audit::Trace& Scheduler::trace() const { return trace_; }

}  // namespace dispatch
