# Design and debugging record

## Class responsibilities

| Type | Responsibility |
|---|---|
| `warehouse::Order` | One order: `id`, `sku`, positive `quantity`. A single SKU per order. |
| `warehouse::PickStation` | One station: `id`, current `stock`, `RobotState` (`idle`/`busy`), and the `current_order_id` it holds. |
| `warehouse::Inventory` | Owns all stations. Registers stations, looks them up, lists them in ID order, filters eligible candidates, performs the atomic dispatch update, and completes a task. No external code may mutate station fields directly. |
| `dispatch::DispatchPolicy` | Abstract strategy. Receives only the already-filtered candidates and returns one station ID. It never reads or mutates inventory state. |
| `dispatch::PriorityPolicy` / `dispatch::StockPolicy` | Concrete strategies (see below). |
| `dispatch::Scheduler` | Orchestrates submit: validate order, filter candidates, call the policy, atomically reserve, append trace. Also matches `station_id` + `order_id` to complete a task. |
| `audit::Trace` | Ordered log of successful dispatch and completion events only. |
| `app` | Input helpers: `normalize_sku`, `valid_station_id`, `valid_order_id`. No inventory rules. |

## Strategy choice

Both strategies receive candidates that are already eligible (`idle` and
`stock >= quantity`) and already sorted by station ID in ascending
lexicographical order.

| Strategy | Rule |
|---|---|
| `priority` | Take the first candidate (smallest station ID). |
| `stock` | Take the candidate with the largest stock; on a tie, take the smaller station ID. |

Example where the two strategies differ with the same initial state and the
same order — `S1 = 1`, `S2 = 5`, both `idle`, `ORDER O1 SKU-A 1`:

- Both stations are candidates (`1 >= 1` and `5 >= 1`).
- `priority` selects `S1` (smallest ID).
- `stock` selects `S2` (largest stock).

Switching the strategy does not require any change to `Scheduler`: it is
injected through `make_policy(name)` and used only through
`DispatchPolicy::select`.

## Namespace boundaries

| Namespace | Files | Responsibility | Allowed dependencies |
|---|---|---|---|
| `warehouse` | `domain.hpp`, `domain.cpp` | Domain objects, stock, robot state | C++ standard library only |
| `dispatch` | `policy.hpp`, `scheduler.hpp` and `.cpp` | Strategies and the dispatch flow | `warehouse`, `audit` |
| `audit` | `trace.hpp`, `trace.cpp` | Ordered event log | C++ standard library only |
| `app` | `cli.hpp`, `cli.cpp` | Input normalization and CLI entry | `dispatch`, `warehouse`, `audit` |

The dependency direction is one-way: `app → dispatch → warehouse`, with
`audit` used by `dispatch`. `warehouse/domain.hpp` includes neither
`dispatch/` headers nor ROS headers, so the domain layer is independent of the
scheduler and the middleware. Every header has an include guard and no header
contains `using namespace`. The single `aim_oop_core` library is linked by
`core_demo`, `public_tests`, `dispatch_cli` and the ROS 2 node.

## State transitions

| Operation | Stock | Robot state | Current order | Trace |
|---|---|---|---|---|
| Dispatch success | selected station decreases by quantity (result `>= 0`) | `idle → busy` | set to the order ID | append `DISPATCH <order> <station>` |
| Dispatch failure | unchanged | unchanged | unchanged | no entry |
| Completion success | unchanged (not restored) | `busy → idle` | cleared | append `COMPLETE <order> <station>` |
| Repeated / wrong completion | unchanged | unchanged | unchanged | no entry |

Global invariants: every station's stock is always `>= 0`, and one robot
executes at most one order at a time. A failed dispatch must not change any
station or the trace; rejection happens before any mutation.

## Debugging evidence

### Reproduction

`src/debug/main.cpp` runs a fixed scenario: `S1=3`, `S2=5`, both idle.

1. `ORDER O1 qty 2` → accepted by `S1`, `S1` stock becomes `1`, `S1` busy.
2. `ORDER O2 qty 6` → `S1` busy, so only `S2` (stock `5 < 6`) is considered; must be rejected.
3. `COMPLETE O1` → `S1` idle, stock stays `1`.
4. `ORDER O3 qty 1` → accepted by `S1`, final `S1` stock `0`.

Build and run:

```bash
cmake -S . -B build
cmake --build build
./build/debug_task
```

### Wrong output before the fix

```text
S1 no -1 yes 0
```

The third field is `S2`'s stock after `O2` is rejected. It is `-1`.

### Root cause

`LegacyDispatcher::submit` decremented the first idle station's stock
**before** checking whether the stock was sufficient:

```cpp
if (!busy_[station_id]) {
    item.second -= quantity;      // mutation happens first
    if (item.second < 0) {
        return {false, "", "insufficient stock"};
    }
    ...
}
```

Rejecting `O2` (quantity `6`) against `S2` (stock `5`) therefore left `S2` at
`-1`, which violates the failure-without-side-effects rule and the global
`stock >= 0` invariant.

### Fix

Validate first, mutate only after every check passes. The original control
flow is preserved: still take the first idle station in station-ID order, and
reject immediately when that station cannot satisfy the order (do not scan
later stations).

```cpp
Decision submit(const std::string& order_id, int quantity) {
    if (quantity <= 0) {
        return {false, "", "invalid quantity"};
    }
    for (auto& item : stock_) {
        const std::string& station_id = item.first;
        if (!busy_[station_id]) {
            if (item.second < quantity) {          // check only
                return {false, "", "insufficient stock"};
            }
            item.second -= quantity;               // mutate after checks
            busy_[station_id] = true;
            orders_[station_id] = order_id;
            return {true, station_id, "accepted"};
        }
    }
    return {false, "", "no available station"};
}
```

### Output after the fix

```text
S1 no 5 yes 0
```

### Boundary verification

The fixed `LegacyDispatcher` was compiled and exercised directly. Each case
lists input, expected result and the actual result observed.

| Case | Input | Expected | Actual |
|---|---|---|---|
| Insufficient stock | `S1=3, S2=5`; `O1 qty 2`; `O2 qty 6` | `S2` rejected, `S2` stock stays `5` | `S1 no 5` |
| Stock exactly equals quantity | `S1=2`; `O1 qty 2` | accepted, `S1` stock `0` | `yes 0` |
| Busy station skipped | `S1=3, S2=5`; `O1 qty 1`; `O2 qty 1` | `O1→S1`, `O2→S2`, `S1` stock `2`, `S2` stock `4` | `S1 S2 2 4` |
| Invalid quantity | `S1=3`; `O1 qty 0`; `O2 qty -1` | both rejected, `S1` stock stays `3` | `no no 3` |

