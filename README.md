# 棋类对战平台（面向对象程序设计大作业 · 第二阶段）

支持 **围棋**、**五子棋**、**黑白棋** 的双人/人机/机机对战，提供命令行和图形界面两种客户端，共用同一套后端。第二阶段新增：黑白棋、两级 AI、用户账户、录像回放、局域网对战（加分项）。

## 编译与运行

需要支持 C++17 的编译器；图形界面另需 Qt 5（Widgets）。

```bash
make            # 命令行版 ./chess
make test       # 单元测试
make gui        # 图形界面 gui/chess_gui（可用 QMAKE=/path/to/qmake 指定 qmake）
make demo       # 演示视频录制程序 gui/demo/chess_demo
```

## 命令行指令

| 指令 | 说明 |
| --- | --- |
| `start <go\|gomoku\|othello> <8-19> [black] [white]` | 开始新游戏；black/white 可为 human/ai1/ai2（默认 human） |
| `restart` | 重新开始本局 |
| `place <行> <列>` | 落子（从 1 开始） |
| `pass` | 虚着，围棋和黑白棋支持 |
| `undo` | 悔棋一步，每方每局最多 3 次 |
| `resign` | 投子认负 |
| `save <文件>` / `load <文件>` | 保存 / 读取局面（新格式含录像帧，兼容旧格式） |
| `replay <文件>` | 进入录像回放模式 |
| `next` / `prev` / `goto <N>` | 回放模式：下一帧 / 上一帧 / 跳转 |
| `end` | 退出回放模式 |
| `register <用户名> <密码>` | 注册账号 |
| `login <用户名> <密码>` | 登录 |
| `logout` | 退出登录 |
| `whoami` | 查看当前登录状态与战绩 |
| `hint` | 隐藏或显示操作提示 |
| `help` / `show` / `exit` | 帮助 / 重新显示棋盘 / 退出 |

图形界面中以上操作都通过鼠标完成：点击交叉点落子，右侧按钮完成其余操作。

## 目录结构

```
src/core/   平台后端：棋盘、棋类规则、备忘录、工厂、会话、命令
src/ui/     界面建造者接口与指挥者（与具体界面技术无关）
src/cli/    命令行客户端
gui/        Qt 图形客户端（gui/demo 为演示视频录制程序）
tests/      单元测试
tools/      生成图形界面素材的脚本
```

## 设计模式

- **享元**：`StoneFactory`（棋子符号）、`StonePixmaps`（棋子图片按尺寸缓存）
- **备忘录**：`GameMemento` 保存完整局面，用于悔棋和存档；`Recording` 追加全部帧用于录像回放
- **工厂**：`GameFactory` 按类型名创建棋类，支持注册新类型
- **建造者**：`UIBuilder` / `UIDirector`，命令行与 Qt 各有一个具体建造者
- **命令**：`Command` 及其子类，命令行解析和图形界面按钮生成同一套命令
- **模板方法**：`Game` 基类实现悔棋、认输、快照等公共流程，子类实现规则
- **策略**：`AIStrategy` 及 `RandomAI`（一级）/ `HeuristicAI`（二级），GameSession 对玩家和 AI 无差异对待
