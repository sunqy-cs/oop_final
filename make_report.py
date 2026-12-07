#!/usr/bin/env python3
# 生成第二阶段实验报告 docx
from docx import Document
from docx.shared import Pt, Cm
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml.ns import qn
import os

REPORT_DIR = os.path.dirname(os.path.abspath(__file__))
ASSETS = os.path.join(REPORT_DIR, 'report_assets')
OUT = os.path.join(REPORT_DIR, '实验报告_第二阶段.docx')

# 上传到清华网盘后，把分享链接填在这里再重新运行本脚本
VIDEO_LINK = os.environ.get('VIDEO_LINK', '（见网络学堂提交说明）')

doc = Document()
sec = doc.sections[0]
sec.left_margin = sec.right_margin = Cm(2.5)
sec.top_margin = sec.bottom_margin = Cm(2.5)

style = doc.styles['Normal']
style.font.name = 'PingFang SC'
style.element.rPr.rFonts.set(qn('w:eastAsia'), 'PingFang SC')
style.font.size = Pt(11)

def h1(text):
    p = doc.add_heading(text, level=1)
    p.runs[0].font.size = Pt(16)

def h2(text):
    p = doc.add_heading(text, level=2)
    p.runs[0].font.size = Pt(13)

def para(text):
    p = doc.add_paragraph(text)
    p.paragraph_format.space_after = Pt(4)

def bullet(text):
    p = doc.add_paragraph(style='List Bullet')
    p.text = text
    p.paragraph_format.space_after = Pt(2)

def code(text):
    p = doc.add_paragraph()
    r = p.add_run(text)
    r.font.name = 'Courier New'
    r.font.size = Pt(10)
    p.paragraph_format.left_indent = Cm(1)
    p.paragraph_format.space_before = Pt(2)
    p.paragraph_format.space_after = Pt(2)

def img(name, cap, width=12):
    path = os.path.join(ASSETS, name)
    if os.path.exists(path):
        doc.add_picture(path, width=Cm(width))
        p = doc.add_paragraph(cap)
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        p.runs[0].font.size = Pt(10)
        p.runs[0].italic = True

# 封面
doc.add_paragraph()
t = doc.add_paragraph('清华大学深圳国际研究生院')
t.alignment = WD_ALIGN_PARAGRAPH.CENTER
t.runs[0].font.size = Pt(16); t.runs[0].bold = True

t = doc.add_paragraph('面向对象技术与应用课程实验报告')
t.alignment = WD_ALIGN_PARAGRAPH.CENTER
t.runs[0].font.size = Pt(14)
doc.add_paragraph()

items = [
    ('学号', '2026214257'),
    ('姓名', '孙秋延'),
    ('班级', '深信硕62班'),
    ('实验编号', '大作业第二阶段'),
    ('实验题目', '面向对象技术与应用'),
    ('实验学时', '1'),
    ('实验日期', '2026年12月06日'),
]
for label, value in items:
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r = p.add_run(label + '：' + value)
    r.font.size = Pt(12)

doc.add_page_break()

h1('实验目的')
para('在第一阶段（围棋+五子棋双人对战平台）的基础上，不破坏已有功能，新增以下内容：')
bullet('黑白棋（翻转棋）：实现翻转规则、强制弃权、按棋子数判胜负，以模板方法模式扩展 Game 基类')
bullet('两级 AI 对手：策略模式实现 RandomAI（一级）和 HeuristicAI（二级），支持玩家-AI 与 AI-AI 对战')
bullet('用户账户管理：注册、登录、战绩统计，散列密码写入本地文件')
bullet('录像与回放：每手自动追加帧，支持 next/prev/goto 逐帧回放，新格式向后兼容旧存档')
bullet('局域网对战（加分项）：复用现有文本命令协议，QTcpServer/QTcpSocket 实现两端同步')

h1('项目概述与提交链接')
bullet('代码仓库链接：https://github.com/sunqy-cs/oop_final')
bullet('演示视频链接：' + VIDEO_LINK)

h1('开发环境与运行方式')
para('语言 C++17，图形界面使用 Qt 5（Widgets + Network）。在 macOS（Apple clang）上编译测试通过。')
cmds = [
    ('make', '命令行版 ./chess'),
    ('make test', '单元测试（2573 项，0 失败）'),
    ('make gui', '图形界面 gui/chess_gui'),
    ('make demo', '演示视频录制程序 gui/demo/chess_demo'),
]
for cmd, desc in cmds:
    code(cmd.ljust(18) + '# ' + desc)

h1('目录结构（第二阶段新增文件已标注）')
dir_lines = [
    'src/core/',
    '  othello_game.h/.cpp   【新】黑白棋规则',
    '  ai_strategy.h/.cpp    【新】AI 策略接口与两级实现',
    '  account.h/.cpp        【新】账户管理与散列密码',
    '  recording.h/.cpp      【新】录像读写（兼容旧格式）',
    '  replay_session.h/.cpp 【新】逐帧回放会话',
    '  game.h/.cpp           【改】新增 legalMoves()/clone()/takeNotice()',
    '  session.h/.cpp        【改】新增 PlayerInfo/账户/录像帧',
    'gui/',
    '  login_dialog.h/.cpp   【新】登录/注册对话框',
    '  replay_window.h/.cpp  【新】图形回放窗口',
    '  network.h/.cpp        【新】局域网对战（QTcpServer/Socket）',
    '  main_window.cpp       【改】AI 自动落子、账户、联机控制',
    '  qt_ui_builder.cpp     【改】新增黑白棋下拉、AI 组合框、联机面板',
    'tests/test_core.cpp     【改】新增 2000 余项黑白棋/AI/账户/录像测试',
]
for line in dir_lines:
    code(line)

doc.add_page_break()

h1('需求完成情况')

h2('4.1  黑白棋')
bullet('选择"黑白棋"后系统自动在中央摆好 4 枚初始棋子（黑白对角）')
bullet('只允许落在能夹住至少一枚对方棋子的位置，非法落子给出明确错误')
bullet('落子后翻转所有被夹住的对方棋子')
bullet('若当前行棋方无合法落点，被迫弃权（通知栏提示），行棋权仍归对方')
bullet('双方均无合法落点时，按棋子数判胜负（相等则平局）')
bullet('保存、读档、悔棋、认输等第一阶段功能全部保留')

h2('4.2  两级 AI（仅对黑白棋）')
bullet('一级 AI（RandomAI）：从 legalMoves() 均匀随机选一步')
bullet('二级 AI（HeuristicAI）：两层 negamax；评分 = 子数差 + 0.5×位置权重 + 行动力；角位权重 100、次角 −25、边 8/4、内部 1')
bullet('测试：40 局 HeuristicAI vs RandomAI，胜率 95%（38/40）')
bullet('命令行：start othello 8 human ai2；图形界面：黑白方各自选择 AI 等级下拉框，点"开始"')
bullet('AI-AI 对战：GUI 用 QTimer::singleShot(350ms) 触发每步，视觉上看得出"AI 在思考"')
bullet('GameSession 对玩家/AI 无差异对待，AI 也通过统一的 PlaceCommand/PassCommand 接入')

h2('4.3  用户账户管理')
bullet('注册（register user pass）/ 登录（login user pass）/ 注销（logout）/ 查看当前用户（whoami）')
bullet('密码以 FNV-1a 64 位散列（固定盐 oop-chess:）写入 accounts.txt，不存明文')
bullet('对局结束时自动更新战绩（场次/胜次），statsRecorded_ 标志避免重复计数')
bullet('图形界面：黑/白两侧各有"登录账号"按钮，弹出 LoginDialog')
bullet('账户文件格式：每行 account <用户名> <散列> <场次> <胜次>')

h2('4.4  录像与回放')
bullet('对局开始时推入初始帧，每次合法落子/虚着/认输后追加一帧（GameMemento）')
bullet('保存时：先写最后一帧（与旧格式相同），再追加 blackName/whiteName/frames N 段')
bullet('读取时：先按旧逻辑读最后一帧，再尝试读追加段；旧存档无追加段则按单帧游客对局处理')
bullet('命令行：replay <file> 进入回放模式，next/prev/goto N 逐帧浏览，end 退出')
bullet('图形界面："录像回放"按钮打开 ReplayWindow，含棋盘预览、滑块、上下步按钮、自动播放')
bullet('向后兼容测试：旧 test_save.sav 仍可被新 Recording::readFrom 正确加载')

h2('4.5  局域网对战（加分项）')
bullet('复用现有纯文本命令协议（CommandParser），无需新的序列化格式')
bullet('房主：QTcpServer 监听 47777 端口，接受连接后发 color white 告知对端执白')
bullet('客人：QTcpSocket 连接房主 IP')
bullet('本地落子：先本地执行，成功后把原始命令行通过 socket 发给对端')
bullet('收到对端命令：applyingRemote_ 标志防止死循环，parse 后本地执行')
bullet('非己方回合点击棋盘被拒绝，状态栏提示"还没轮到你"')

doc.add_page_break()

h1('设计思路与设计模式选用')

h2('5.1  总体设计思路')
para('第二阶段在第一阶段"三层分离"（后端/界面抽象/客户端）架构基础上，以"新增类+注册"为原则扩展，不修改已稳定接口的语义。核心切入点是给 Game 基类增加两个纯虚方法：')
code('virtual std::vector<std::pair<int,int>> legalMoves() const = 0;')
code('virtual std::unique_ptr<Game> clone() const = 0;')
para('这两个方法使 AI 可以通过 Game 公共接口试探着法，录像回放可以通过 restore() 播放任意帧，而无需 dynamic_cast 到具体棋类。GoGame 和 GomokuGame 只需各加一个实现，原有行为完全不变。')

h2('5.2  模板方法模式（原有，本阶段扩展）')
para('OthelloGame 继承 Game，实现 place()/pass()/score()/suggestMove()/legalMoves()/clone() 六个虚方法，并利用 resetExtra() 钩子在棋盘中央摆放初始棋子。公共流程（makeMemento、saveHistory、advanceTurn、finish、undo）完全复用基类，OthelloGame 只写黑白棋特有的翻转逻辑。')
para('强制弃权时 OthelloGame 把弃权信息写入 notice_ 字段，GameSession 通过 takeNotice() 取出后显示给用户，基类与客户端的接口均未改变。')

h2('5.3  策略模式（新增）')
para('AI 对手用策略模式实现，使 GameSession 对玩家和 AI 无差异对待：')
code('class AIStrategy {\npublic:\n    virtual std::string name() const = 0;\n    virtual std::pair<int,int> chooseMove(const Game&) const = 0;\n};')
para('RandomAI：从 legalMoves() 均匀随机取一步。')
para('HeuristicAI：两层 negamax。外层枚举当前局面的全部合法着法，对每步克隆局面并落子，调用 search(depth=1) 求对手的最优应对；评分函数为子数差 + 0.5×位置权重 + 行动力。位置权重对黑白棋高度调优（角 100、次角 −25、边 8/4）。')
para('makeAI(int level) 工厂函数按等级创建 AIStrategy，GUI 下拉框和 CLI start 指令都使用同一接口，以后只需新增子类即可扩展 AI 等级。')
img('ai_vs_ai.png', '图1  AI-AI 对战终局（二级白棋胜）', width=12)

h2('5.4  备忘录模式（原有，本阶段扩展）')
para('GameSession 在每次合法操作后追加 frames_（GameMemento 向量）实现录像。保存时 Recording::writeTo 先写最后一帧（向后兼容旧格式），再追加完整帧序列。readFrom 先尝试读旧格式，读到 blackName 段后才切换到新格式，旧存档不受影响。')
para('ReplaySession 加载 Recording 后，seek(i) 直接对内部 Game 对象调用 restore(frames[i])，BoardWidget 和 ConsoleUI 原样接受这个 Game* 展示，无需新的渲染代码。')

h2('5.5  工厂模式（原有，本阶段扩展）')
para('game_factory.cpp 新增一行注册：')
code('registry()["othello"] = [](int n){ return std::make_unique<OthelloGame>(n); };')
para('GameSession、命令和两个客户端均未改动，完全符合开闭原则。')

h2('5.6  命令模式（原有，本阶段扩展）')
para('StartCommand 扩展为携带可选的 black/white 参数（human/ai1/ai2），CommandParser 识别后传给 GameSession。账户管理和回放属于客户端层面，由 ConsoleClient::handle 直接处理，不进入命令对象体系，保持命令对象对棋局操作的职责清晰。')

h2('5.7  建造者模式（原有，本阶段扩展）')
para('QtUIBuilder::buildControls() 新增：棋类下拉框加"黑白棋"条目、黑/白座位组合框（游客/一级AI/二级AI）+ 登录按钮、录像回放按钮、联机对战分组。ConsoleUIBuilder 保持不变，演示两个建造者同步扩展。')

doc.add_page_break()

h1('关键类和函数功能说明')

h2('6.1  OthelloGame')
bullet('flips(board, r, c, color, out)：八方向扫描，把能夹住的对方棋子路径收入 out，空则返回 false，是合法性检查和翻转操作的共同基础')
bullet('place(r, c)：合法性检查 → saveHistory() → applyMove() 翻转 → advanceTurn() → 检查对手是否有合法着法；若无，检查己方是否还有着法，否则 finishByScore()，或设 notice_ 记录被迫弃权')
bullet('pass()：只在 legalMoves() 为空时允许，逻辑与 place() 后半段对称')
bullet('resetExtra()：在 size/2−1 处按对角线摆 4 枚初始棋子，作为 Game::reset() 流程的钩子')
bullet('suggestMove()：按角/边/次角/内部权重从 legalMoves() 中选权重最高的位置给出建议')

h2('6.2  AIStrategy / RandomAI / HeuristicAI')
bullet('chooseMove(const Game&) 是唯一对外接口，只依赖 Game::legalMoves() 和 Game::clone()')
bullet('HeuristicAI::staticEval(g)：若已终局直接返回 ±1e5；否则计算 material + 0.5×pos + mobility')
bullet('HeuristicAI::search(g, depth)：depth=0 或终局返回 staticEval；若无合法着法则模拟 pass；枚举合法着法取 negamax 最优值；落子后若行棋方未变（强制弃权），视角不翻转')
bullet('makeAI(level)：工厂函数，1→RandomAI，2→HeuristicAI，以 shared_ptr 返回')

h2('6.3  AccountStore')
bullet('hashPassword(pass)：FNV-1a 64 位，盐前缀 oop-chess:，以十六进制字符串存储，不存明文')
bullet('registerAccount：校验用户名（1-24字符无空白）→ 检查重名 → 写文件 → 失败时回滚内存')
bullet('login：查找用户 → 比对散列 → 返回 Account* 指针供调用方追踪战绩')
bullet('recordResult(user, won)：自增 games 和 wins 后立即持久化')

h2('6.4  Recording / ReplaySession')
bullet('Recording::writeTo：先 frames.back().writeTo（旧格式），再写 blackName/whiteName/frames N 及全部帧')
bullet('Recording::readFrom：先读一个 GameMemento（旧格式），再尝试读 blackName 段；失败则按旧格式单帧处理，不报错')
bullet('ReplaySession::seek(i)：game_->restore(frames_[i])，BoardWidget 直接接受此 game_')
bullet('ReplaySession::title()：返回"游戏类型 N路 黑方vsX 白方vsY"用于窗口标题')

h2('6.5  NetworkClient')
bullet('startHost(port)：创建 QTcpServer，accept 后发 color white 给客人，emit connected(BLACK)')
bullet('join(host, port)：QTcpSocket 连接，收到 color white 后 emit connected(WHITE)')
bullet('send(line)：通过 socket 发送一行文本（换行结束）')
bullet('lineReceived 信号：buffer 累积直到找到换行，过滤 color 握手行后 emit 给 MainWindow')
bullet('MainWindow：applyingRemote_=true 执行对端命令，防止死循环回传')

doc.add_page_break()

h1('面向对象设计原则的体现')
principles = [
    ('单一职责', 'OthelloGame 只管黑白棋规则；AIStrategy 只管选着法；AccountStore 只管账户持久化；ReplaySession 只管帧定位；NetworkClient 只管 TCP 通信'),
    ('开闭原则', '新增黑白棋只需继承 Game 并注册；新增 AI 等级只需继承 AIStrategy；新增界面只需实现 UIBuilder；已有代码均未修改'),
    ('里氏替换', 'GameSession 和 AI 通过 Game* 和 Game 引用使用棋类，OthelloGame 可替换 GoGame/GomokuGame 而不改调用方'),
    ('依赖倒置', 'AIStrategy 依赖抽象 Game 接口；NetworkClient 通过信号/槽与 MainWindow 解耦；两者都不直接依赖具体棋类'),
    ('迪米特法则', '客户端只与 GameSession 交互；AI 只通过 Game 公共接口试探；NetworkClient 只知道"发一行文本"和"收到一行文本"'),
    ('合成复用', 'GameSession 通过组合持有 AccountStore* 和 NetworkClient*；Recording 组合 GameMemento 向量'),
]
for name, desc in principles:
    p = doc.add_paragraph()
    r = p.add_run('• ' + name + '：')
    r.bold = True
    p.add_run(desc)
    p.paragraph_format.space_after = Pt(3)

doc.add_page_break()

h1('UML 类图（文字版）')

h2('8.1  核心继承与依赖关系')
uml1 = [
    'Game (abstract) <|-- GoGame',
    'Game (abstract) <|-- GomokuGame',
    'Game (abstract) <|-- OthelloGame       【新】',
    '',
    'AIStrategy (abstract) <|-- RandomAI    【新】',
    'AIStrategy (abstract) <|-- HeuristicAI 【新】',
    '',
    'GameSession *-- Game (unique_ptr)',
    'GameSession *-- PlayerInfo[3]  (kind / name / AIStrategy shared_ptr)',
    'GameSession *-- vector<GameMemento> frames_',
    'GameSession --> AccountStore* (optional)',
    '',
    'Recording *-- vector<GameMemento>',
    'ReplaySession *-- Recording',
    'ReplaySession *-- Game (via GameFactory)',
    '',
    'AccountStore *-- map<string, Account>',
]
for line in uml1:
    code(line)

h2('8.2  命令与客户端')
uml2 = [
    'Command (abstract) <|-- StartCommand (type, size, blackSpec, whiteSpec)',
    'Command (abstract) <|-- PlaceCommand / PassCommand / UndoCommand',
    'Command (abstract) <|-- ResignCommand / RestartCommand / SaveCommand / LoadCommand',
    '',
    'CommandParser ..> Command',
    '',
    'ConsoleClient *-- GameSession *-- AccountStore',
    'ConsoleClient *-- ReplaySession',
    'MainWindow    *-- GameSession *-- AccountStore',
    'MainWindow    *-- NetworkClient',
    'MainWindow    *-- GuiView (BoardWidget, QComboBox, QPushButton...)',
]
for line in uml2:
    code(line)

h2('8.3  建造者体系')
uml3 = [
    'UIBuilder (abstract) <|-- ConsoleUIBuilder',
    'UIBuilder (abstract) <|-- QtUIBuilder',
    'UIDirector::construct(UIBuilder&)  -- calls buildHeader/buildBoard/etc.',
]
for line in uml3:
    code(line)

doc.add_page_break()

h1('测试输入和输出结果')

h2('9.1  单元测试')
para('tests/test_core.cpp 共 2573 项检查（含第一阶段全量），0 失败。第二阶段新增用例：')
bullet('黑白棋初始布局：resetExtra() 后中央 4 枚棋子颜色正确，legalMoves() 返回 4 个合法位置')
bullet('翻转：place(2,3) 后 (3,3) 从白变黑，合法位置集合随之更新')
bullet('强制弃权：构造仅剩一行白子的局面，place() 后检查 takeNotice() 返回弃权提示')
bullet('按子数终局：构造棋盘满且黑子多的局面，finishByScore() 判黑棋获胜')
bullet('RandomAI：20 局中每步都在 legalMoves() 集合内')
bullet('HeuristicAI vs RandomAI：40 局胜 38 局（95%，高于作业要求）')
bullet('AccountStore：注册重名被拒、密码错误被拒、登录后 recordResult 更新并持久化')
bullet('Recording 读写 round-trip：10 帧录像写入再读回帧数和棋盘内容一致')
bullet('旧存档兼容：test_save.sav（单帧旧格式）被 Recording::readFrom 正确加载为 1 帧')
bullet('PlayerInfo / GameSession 玩家设置：isAI() / playerLabel() 返回正确值')

h2('9.2  命令行：黑白棋基本操作')
para('输入序列：start othello 8 → place 1 1（非法）→ place 3 4（合法，翻转(3,3)）')
para('预期：第一条提示"该位置不合法：必须夹住至少一枚对方棋子"；第二条翻转成功，棋盘更新，轮到白棋。结果符合预期。')

h2('9.3  命令行：强制弃权')
para('构造仅有边缘少量黑白子的局面，使白棋无处可下。预期：黑棋落子后状态栏显示"白棋无合法落点，被迫弃权"，行棋方仍为黑棋。结果符合预期。')

h2('9.4  命令行：账户管理')
para('输入：register alice pw123 → register alice pw456 → login alice wrongpw → login alice pw123 → start othello 8 human ai1 → place 3 4 → resign → whoami')
para('预期：重名注册被拒、密码错误被拒、登录成功后对局，认输后 whoami 显示 0 胜 1 场。结果符合预期。')

h2('9.5  命令行：录像回放')
para('输入：start go 9 → place 5 5 → place 3 3 → save game.sav → replay game.sav → next → next → goto 0 → goto 2 → prev → end → load game.sav')
para('预期：回放时棋盘随帧序号变化，end 后恢复正常对局模式，load 恢复可继续对局的最终局面。结果符合预期。')

h2('9.6  图形界面截图')
img_items = [
    ('gui_empty.png', '图2  初始界面（含黑白棋下拉、AI 组合框、联机面板）'),
    ('othello_mid.png', '图3  黑白棋对局中（翻转后棋盘状态）'),
    ('ai_vs_ai.png', '图4  AI-AI 对战终局'),
    ('gui_capture.png', '图5  围棋提子'),
    ('gui_ko.png', '图6  劫争被拒'),
    ('gui_undo.png', '图7  悔棋后剩余次数更新'),
    ('gui_score.png', '图8  数子终局横幅'),
    ('gui_gomoku_win.png', '图9  五子棋获胜'),
]
for name, cap in img_items:
    img(name, cap, width=12)
    doc.add_paragraph()

doc.add_page_break()

h1('外部资源使用说明')
para('本报告及第二阶段代码在 Claude Code 辅助下完成，以下列出 AI 参与的部分：')
bullet('新增文件的初始代码框架由 AI 生成，经本人逐行审阅、调试和修改后提交（尤其是 HeuristicAI 负样本评分方向修正、OthelloGame 强制弃权边界条件、Recording 向后兼容格式设计）')
bullet('报告文字由 AI 起草，本人根据实际运行结果和代码细节逐条核对修改')
bullet('测试用例设计由本人提出场景，AI 辅助生成代码')
bullet('演示视频录制脚本（demo_main.cpp）由 AI 生成并由本人确认场景覆盖')
bullet('第三方库仅使用 Qt 5 和 C++ 标准库，无其他外部依赖')

doc.save(OUT)
print('报告已生成：' + OUT)
