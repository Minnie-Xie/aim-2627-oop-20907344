#include "warehouse/domain.hpp"

#include <cctype>
#include <stdexcept>

namespace warehouse {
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

void Inventory::add_station(const std::string& station_id, int stock) {
    // 先完成全部校验，再写入容器，避免留下非法状态。
    if (!valid_identifier(station_id)) {
        throw std::invalid_argument(
            "station id must be non-empty without surrounding whitespace");
    }
    if (stock < 0) {
        throw std::invalid_argument("station stock must be non-negative");
    }
    if (stations_.find(station_id) != stations_.end()) {
        throw std::invalid_argument("station already registered: " + station_id);
    }
    stations_.emplace(
        station_id,
        PickStation{station_id, stock, RobotState::idle, std::string{}});
}

std::optional<PickStation> Inventory::station(
    const std::string& station_id) const {
    const auto it = stations_.find(station_id);
    if (it == stations_.end()) {
        return std::nullopt;
    }
    return it->second;
}

std::vector<PickStation> Inventory::stations() const {
    std::vector<PickStation> result;
    result.reserve(stations_.size());
    // std::map 已按站点 ID 升序保存，直接遍历即为字典序。
    for (const auto& entry : stations_) {
        result.push_back(entry.second);
    }
    return result;
}

std::vector<PickStation> Inventory::available_for(const Order& order) const {
    std::vector<PickStation> result;
    if (order.quantity <= 0) {
        return result;
    }
    for (const auto& entry : stations_) {
        const PickStation& candidate = entry.second;
        if (candidate.robot_state == RobotState::idle &&
            candidate.stock >= order.quantity) {
            result.push_back(candidate);
        }
    }
    return result;
}

bool Inventory::reserve(const Order& order, const std::string& station_id) {
    if (order.quantity <= 0) {
        return false;
    }
    const auto it = stations_.find(station_id);
    if (it == stations_.end()) {
        return false;
    }
    PickStation& station = it->second;
    if (station.robot_state != RobotState::idle ||
        station.stock < order.quantity) {
        return false;
    }
    // 三项更新在同一次状态转换中完成，失败路径不会执行到这里。
    station.stock -= order.quantity;
    station.robot_state = RobotState::busy;
    station.current_order_id = order.id;
    return true;
}

bool Inventory::finish(const std::string& station_id,
                       const std::string& order_id) {
    const auto it = stations_.find(station_id);
    if (it == stations_.end()) {
        return false;
    }
    PickStation& station = it->second;
    if (station.robot_state != RobotState::busy ||
        station.current_order_id != order_id) {
        return false;
    }
    // 库存不恢复，货物已被拣出。
    station.robot_state = RobotState::idle;
    station.current_order_id.clear();
    return true;
}

}  // namespace warehouse
