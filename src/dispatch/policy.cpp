#include "dispatch/policy.hpp"

namespace dispatch {
namespace {

class PriorityPolicy final : public DispatchPolicy {
public:
    std::string name() const override;
    std::optional<std::string> select(
        const warehouse::Order& order,
        const std::vector<warehouse::PickStation>& candidates) const override;
};

class StockPolicy final : public DispatchPolicy {
public:
    std::string name() const override;
    std::optional<std::string> select(
        const warehouse::Order& order,
        const std::vector<warehouse::PickStation>& candidates) const override;
};

}  // namespace

std::unique_ptr<DispatchPolicy> make_policy(const std::string& name) {
    if (name == "priority") {
        return std::make_unique<PriorityPolicy>();
    }
    if (name == "stock") {
        return std::make_unique<StockPolicy>();
    }
    // 未知策略交由 Scheduler 构造函数的空指针校验报错。
    return nullptr;
}

std::string PriorityPolicy::name() const { return "priority"; }

std::optional<std::string> PriorityPolicy::select(
    const warehouse::Order&,
    const std::vector<warehouse::PickStation>& candidates) const {
    if (candidates.empty()) {
        return std::nullopt;
    }
    // 候选列表已按站点 ID 字典序升序，首项即最小 ID。
    return candidates.front().id;
}

std::string StockPolicy::name() const { return "stock"; }

std::optional<std::string> StockPolicy::select(
    const warehouse::Order&,
    const std::vector<warehouse::PickStation>& candidates) const {
    if (candidates.empty()) {
        return std::nullopt;
    }
    const warehouse::PickStation* best = &candidates.front();
    for (const auto& candidate : candidates) {
        // 仅在严格更大时替换，保持平局时字典序更小的站点胜出。
        if (candidate.stock > best->stock) {
            best = &candidate;
        }
    }
    return best->id;
}

}  // namespace dispatch
