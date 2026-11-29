# AIM 2627 C++ OOP Coursework 02

仓库拣货机器人任务分配系统。全部任务规格见 [Problem.pdf](Problem.pdf)，本 README 只负责本地启动。

```bash
cmake -S . -B build
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
./build/debug_task
```

## 修改范围

- 可以修改：`include/`、`src/`、`README.md`、`docs/`。
- 不要修改：`tests/`、`tools/`、`.github/`、`CMakeLists.txt`、`Problem.pdf`。
- `src/debug/main.cpp` 是 Q4 的独立调试任务；不要通过绕开缺陷的输出方式得分。

## ROS 2 演示

ROS 2 部分在 `ros2_ws/` 中独立构建，复用 `include/` 和 `src/` 的核心实现。课程使用 ROS 2 Jazzy，演示不依赖硬件。命令见题面 Q2。

## 文档交付

在 `docs/README.md` 和 `docs/DESIGN.md` 中完成 Q5。初始文件只是提示骨架，正式要求以题面为准。

## Agent 会话归档

允许并鼓励合理使用 AI 辅助开发，但必须保留可核对的过程记录。参照 Python CW 与 C++ Assessment 01，本作业使用 Agent Session Commit（AgentLedger）v0.1.5。

在个人学生仓库根目录配置，不要在教师完整目录或其他项目中安装：

```bash
python -m venv .venv-agent-session-commit
source .venv-agent-session-commit/bin/activate
python -m pip install --index-url https://pypi.org/simple 'agent-session-commit[pre-commit]==0.1.5'
agent-session-commit install --pre-commit
agent-session-commit status
```

每次正常 `git commit` 后，post-commit hook 会把新增 AI 会话打包到 `.agent-sessions/bundles/` 并 amend 到同一提交。`.agent-sessions/bundles/` 必须提交；`.agent-sessions/source/` 与 `.venv-agent-session-commit/` 已忽略。没有使用 AI 时，在 README 末尾明确声明并提供开发记录。

提交前检查：

```bash
git rev-parse HEAD
git show --stat HEAD -- .agent-sessions/
```

## AI 使用与开发过程（你来写）

使用 AI Trae IDE 内置 AI 代码助手（Seed-Code）；未采纳它解析题目的一些复杂建议，我按要求梳理题目之后将修改的建议提交给agent让它写代码。由agent和CMake build验证结果，归档在 `.agent-sessions/bundles/`20261129T010522Z-11100-1795914322579527838.tar.gz。由于按照仓库中的代码装好钩子之后显示founder为0（已有对话记录的情况下），所以直接让agent归档了记录。以防万一，将对话记录附在README.md中。

AI记录

## 对话记录（问答形式）

以下为本次作业相关的对话整理，按时间顺序排列；与作业无关的闲聊未列入。

**问：把这个文件夹打开。**
答：识别当前目录为 AIM 2627 C++ OOP Coursework 02 仓库，主题为仓库拣货机器人任务分配系统。列出主要结构：`include/`、`src/`、`tests/public_tests.cpp`、`tools/`、`docs/`、`ros2_ws/`、`Problem.pdf`、`.agent-sessions/`，并给出 `cmake -S . -B build && cmake --build build --parallel 4`、`ctest --test-dir build --output-on-failure`、`./build/debug_task` 等入口命令。

**问：我的项目里装了 agent-session-commit 工具，但 `agent-session-commit status` 显示 `Project session files found: 0`。背景是 Trae 装在 Windows 主机上，通过 Remote-SSH 连接 Linux 虚拟机，项目在 `/home/minnie/aim-2627-oop-20907344`。请排查并修复：读 `.agent-sessions/source` 和 `.git/hooks/pre-commit`，搜索 Trae 远程服务端会话目录，必要时写同步脚本或修改 source，最后验证非 0。**
答：读取配置后确认 `agent=trae`、`source=.agent-sessions/source`，该目录为空。检查已安装包源码发现：trae 适配器只扫描文本导出文件（`.jsonl/.json/.md/.txt/.yaml/.yml`），且要求首行 JSON 中的 `cwd` 严格等于仓库根；SQLite 源不支持 trae。会话数据实际位于虚拟机的 `~/.trae-cn-server/ai-agent/database.db`，不需要从 Windows 同步。给出导出脚本思路：只读复制 db/wal/shm，把属于本仓库的会话导出为带 `cwd` 头的 JSONL 到 `.agent-sessions/source/`。

**问：好的，执行吧。**
答：当时会话为只读 Chat 模式，没有终端和写文件权限，无法代为执行；提供可复制命令序列，并说明可切换到带终端的 Agent 模式。

**问：好的，切换到 @Solo Coder 执行吧。**
答：说明模式切换需要用户在输入框选择，无法由助手自行切换；提供包含仓库路径、已知事实、目标和约束的交接卡，供新会话使用。

**问：好的，执行吧。**
答：确认当前仍是只读会话，再次给出可手动执行的检查命令，包括复制数据库后用 sqlite3 查看 `.tables` 和 `.schema`。

**问：结果 `python3 ~/bin/export_trae_sessions.py --inspect` 报 `No such file or directory`。**
答：解释脚本未创建是因为只读模式无法写文件；改为提供一段内联 Python，直接复制 `database.db` 及 wal/shm 到临时目录，打印所有表、列、行数，并检测哪些行包含本仓库路径。

**问：1。**
答：指出只收到一个字符，输出可能被截断，请重新贴完整 schema 或报错信息。

**问：完成 Q1。**
答：先阅读 `Problem.pdf`、公开测试和各模块骨架，说明 Q1 的精确语义需要以题面为准；要求提供 PDF 文本，重点确认候选筛选、策略平局、失败副作用、Trace 格式、ID 校验等边界。

**问：在 README.md 末尾加一句话“AI记录”。**
答：在 README 末尾追加 `AI记录`，并说明此时已具备实际执行和编辑能力。

**问：查看 problem 文件 pdf 内的要求，总结出做题要求。**
答：提取题面后总结：Q1 核心库 25 分、Q2 ROS 2 20 分、Q3 结构 20 分、Q4 调试 20 分、Q5 文档 15 分；列出全局领域规则、两种策略、Q1–Q5 验收方式、允许/禁止修改路径、Agent 会话归档要求和最终检查表。

**问：这是我根据你的回复的理解。先按照我的指令完成代码，再告诉我我有哪些没有考虑到的 bug。**
答：实现 `src/warehouse/domain.cpp`、`src/dispatch/policy.cpp`、`src/dispatch/scheduler.cpp`、`src/audit/trace.cpp`、`src/app/cli.cpp`，并用公开测试、demo、结构检查和额外边界用例验证。随后指出遗漏点：`app` 三个规范化函数、`submit` 对 order_id/SKU/数量的校验、`submit_all`、Trace 精确字符串格式、`complete` 的 `failure_reason`、策略返回空、reserve 二次校验、stock 平局对候选顺序的依赖、ID 校验不应误伤内部空格、`quantity<=0` 时 `available_for` 行为、`stations()` 顺序、Q4 仍需单独修复，以及本机 `LD_LIBRARY_PATH` 导致的 GLIBCXX 问题。

**问：进一步给出明确指令：complete 要求 order_id 和 station_id 都精确匹配；Trace 只在成功派单/完成时写 `DISPATCH order station` / `COMPLETE order station`；normalize_sku 去首尾空白再转大写；valid_station_id/valid_order_id 拒绝空串和首尾空白；用题面 S1=3、S2=2、priority 的五步用例验证；四个命名空间职责、include guard、禁止头文件 using namespace、核心库三方链接；debug 只改 `src/debug/main.cpp`，先校验后扣减，目标输出 `S1 no 5 yes 0`；ROS 2 按 300ms 六事件、自动退出、六条输出严格一致。**
答：按指令逐项落实并实测。五步用例状态演变为：O1 接受 S1；O2 接受 S2；O3 拒绝且无副作用；COMPLETE O1 成功；O4 因库存/忙碌条件不满足而拒绝。Trace 最终为三条成功记录。Q4 输出由 `S1 no -1 yes 0` 变为 `S1 no 5 yes 0`，并通过库存不足、恰好相等、忙碌站跳过、非法数量等边界测试。`validate_structure.py` 输出 `Structure OK`。ROS 2 构建成功，六条输出与要求一致，两节点自动退出。

**问：好的，补齐 Q5 剩余小节。**
答：补齐 `docs/README.md` 的构建测试、Q4 运行说明、ROS 2 命令、六条输出对照、故障排查；补齐 `docs/DESIGN.md` 的类职责、策略对比示例、命名空间边界、状态转换表，并保留 Q4 调试证据和边界验证记录。

**问：好的，提交吧。**
答：提交 Q1、Q4、文档与 Agent 会话归档。pre-commit 通过，post-commit 将 `.agent-sessions/bundles/` 中的归档 amend 到同一提交，最终提交为 `d5d6b9c`。

**问：再次强调 ROS 2 构建方式、初始 S1=3/S2=2/priority、300ms 固定事件、自动退出和六条严格输出。**
答：按文档命令重新构建并运行，实测六条输出完全一致，事件间隔约 0.300 秒，拒绝行无尾随空格，launch 返回 0。说明 ROS 包直接编译 `include/` 与 `src/` 核心源文件，未复制调度逻辑。

**问：禁止硬编码六条输出；禁止在 ROS 节点复制库存扣减、候选筛选或状态机；禁止硬件/GUI/外部数据库/互联网依赖。**
答：审查 `simulator_node.cpp` 和 `dispatcher_node.cpp`：六条结果由核心库状态转换产生；simulator 中的固定字符串是输入事件而非硬编码输出；dispatcher 只解析事件、调用核心库、发布结果；依赖仅 `rclcpp` 与 `std_msgs`。另提示 dispatcher 中一个不可达的四字段 COMPLETE 分支可在答辩前清理，但不影响合规性。

**问：只允许修改 `include/**`、`src/**`、`docs/**`、`README.md` 和 Agent 归档，删除其他位置的修改并恢复原样。**
答：对比初始提交，发现唯一越界文件为误生成的 `e HEAD`，内容是某次 git 输出。提交 `7d7cc24` 删除该文件；此后变更集只剩允许路径。

**问：好的，推送到 origin/main。**
答：推送到 `https://github.com/Minnie-Xie/aim-2627-oop-20907344.git`，本地与 `origin/main` 同步。

**问：ROS 工作区结构完整且链接核心库；运行时六事件序列由私有 grader 验收。Q2 仍然显示待完成。**
答：定位到 `tools/summarize.py` 的 Q2 检查是在 ROS 包 CMakeLists 中搜索 `aim_oop_core`，而模板实际库名为 `warehouse_core`；`validate_structure.py` 又要求出现 `warehouse_core`。因此公开 Q2 状态与 ROS 实际功能无关。尝试用 `add_library(aim_oop_core ALIAS warehouse_core)` 验证，Q2 可变为通过，但这会修改禁改的构建文件。

**问：`ros2_ws/` 可以改。**
答：在用户明确许可后加入别名，验证 Q1–Q5 公开状态全部通过、结构检查通过、ROS 构建和六事件运行正常；提交 `4730301` 并推送。同时提醒仓库 CI 白名单仍可能把 `ros2_ws/` 判为越界。

**问：`ros2_ws/` 不能改，先恢复吧，恢复之后以“aim-2627-oop-20907344”push 到 github 仓库。**
答：使用 revert 提交 `0e0771e` 恢复 ROS CMakeLists 原样，避免强推；随后推送到 `Minnie-Xie/aim-2627-oop-20907344` 的 `main`。Q2 公开状态回到待完成，工作区干净。

**问：好的，执行吧（随后选择“核查远端与 CI 状态”）。**
答：核查结果：本地与 `origin/main` 同步于 `0e0771e`；相对初始提交只修改 `src/`、`docs/`、根 README 和 Agent 归档，白名单干净。GitHub Actions 记录为：Run 1/2 成功，Run 3 因越界文件 `e HEAD` 失败，Run 4 删除后成功，Run 5 因修改 `ros2_ws/` 失败，Run 6 回滚后成功。当前 CI 徽章为 passing。Q2 的公开 summary 仍显示待完成，但不影响 CI 通过。

**问：把我们的对话记录附在 README 这个 markdown 文件最后。**
答：曾在 README 末尾追加一份开发摘要；用户随后指出需要保留原有内容并改为完整问答形式。

**问：恢复 README 原有内容，并把对话记录以问和答的形式完整附在后面。你把我写的 AI 使用过程挤掉了。**
答：先恢复 README 到原有提交内容，保留原“AI 使用与开发过程”说明和“AI记录”，再在其后追加本问答记录；不改动原有段落。
