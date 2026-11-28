# Operation and verification

All commands below start from the repository root unless stated otherwise.

## Build

```bash
cmake -S . -B build
cmake --build build --parallel 4
./build/public_tests
./build/core_demo
python3 tools/validate_structure.py
```

Expected results:

- `./build/public_tests` prints `PUBLIC 2/2` and exits with code `0`.
- `./build/core_demo` prints `AIM OOP CW2 1.0` and exits with code `0`.
- `python3 tools/validate_structure.py` prints `Structure OK`.

The same steps can be run in one command with `./tools/check.sh`.

## Debug output

`src/debug/main.cpp` is an independent legacy controller used by Q4. Build it
with the commands above, then run:

```bash
./build/debug_task
```

- Before the fix the program prints `S1 no -1 yes 0`.
- After the fix it prints `S1 no 5 yes 0`.

The fields are: accepted station for `O1`, result of `O2` (`yes`/`no`), the
remaining stock of `S2` after the rejected `O2`, the result of `O3`, and the
final stock of `S1`.

## ROS 2 demo

Requires Ubuntu 24.04 and ROS 2 Jazzy.

```bash
source /opt/ros/jazzy/setup.bash
cd ros2_ws
colcon build --symlink-install
source install/setup.bash
ros2 launch warehouse_dispatch warehouse_demo.launch.py
```

Expected output (exactly these six results, in this order):

| Input event (`/warehouse_events`) | Output (`/dispatch_results`) |
|---|---|
| `ORDER O1 SKU-A 1` | `ACCEPT O1 S1` |
| `ORDER O2 SKU-A 1` | `ACCEPT O2 S2` |
| `ORDER O3 SKU-A 2` | `REJECT O3` |
| `COMPLETE O1` | `COMPLETE O1` |
| `ORDER O4 SKU-A 3` | `REJECT O4` |
| `WAIT 1` | `WAITED 1` |

After `WAITED 1` the simulator and the dispatcher exit on their own and
`ros2 launch` returns to the shell prompt. Rejection lines have no trailing
spaces.

## Failure notes

1. `ros2: command not found` or `colcon: command not found`
   - The ROS 2 environment is not loaded. Run
     `source /opt/ros/jazzy/setup.bash` in the same shell before building or
     launching. For `colcon`, install `python3-colcon-common-extensions`.
2. `ros2 launch` does not return to the prompt after `WAITED 1`
   - Check for leftover nodes with `ros2 node list`. The dispatcher calls
     `rclcpp::shutdown()` on `WAIT`, and the simulator shuts down after it has
     published all six events. If a node remains, verify the workspace was
     rebuilt after editing (`colcon build --symlink-install`) and that
     `source install/setup.bash` was run.
3. Build fails with `GLIBCXX_3.4.32 not found`
   - An incompatible `libstdc++.so.6` is on `LD_LIBRARY_PATH`. Run the build
     with `env -u LD_LIBRARY_PATH` (or unset the variable) so the system
     toolchain is used.
