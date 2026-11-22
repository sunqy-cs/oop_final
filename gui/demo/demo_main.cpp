// 演示视频录制程序：驱动真实的图形界面和命令行客户端，逐帧截图交给 ffmpeg 编码。
// 用法：chess_demo <输出.mp4>
#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QMouseEvent>
#include <QPainter>
#include <QPlainTextEdit>
#include <QProcess>
#include <QScrollBar>
#include <QThread>
#include <cmath>
#include <sstream>
#include "../../src/cli/console_client.h"
#include "main_window.h"

static const int W = 1280, H = 820, BAR = 84, FPS = 15;

class Recorder {
public:
    Recorder(const QString& out) {
        ff_.setProcessChannelMode(QProcess::ForwardedErrorChannel);
        ff_.start("ffmpeg", {"-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "bgra", "-s",
                             QString("%1x%2").arg(W).arg(H), "-r", QString::number(FPS), "-i", "-", "-c:v",
                             "libx264", "-preset", "veryfast", "-crf", "20", "-pix_fmt", "yuv420p", out});
        ff_.waitForStarted();
    }
    ~Recorder() {
        ff_.closeWriteChannel();
        ff_.waitForFinished(-1);
    }

    void setStage(QWidget* w) { stage_ = w; }
    void hideCursor() { cursor_ = {-100, -100}; }
    void caption(const QString& c) { caption_ = c; }

    void hold(double sec) { emit_(compose(), int(sec * FPS)); }

    void card(const QString& title, const QString& sub, double sec) {
        QImage img(W, H, QImage::Format_RGB32);
        img.fill(QColor(40, 30, 20));
        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QColor(240, 210, 160));
        p.setFont(QFont("PingFang SC", 46, QFont::Bold));
        p.drawText(QRect(0, H / 2 - 120, W, 100), Qt::AlignCenter, title);
        p.setPen(QColor(220, 220, 220));
        p.setFont(QFont("PingFang SC", 22));
        p.drawText(QRect(80, H / 2, W - 160, 200), Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, sub);
        p.end();
        emit_(img, int(sec * FPS));
    }

    // 光标平滑移动到某个控件内的位置；经过棋盘时发送鼠标移动事件，显示落子预览
    void moveTo(QWidget* target, QPoint local, double sec = 0.6) {
        QPoint dst = target->mapTo(stage_, local);
        QPoint src = cursor_;
        int n = std::max(1, int(sec * FPS));
        for (int i = 1; i <= n; i++) {
            double t = i / double(n);
            t = t * t * (3 - 2 * t);
            cursor_ = src + (dst - src) * t;
            hover();
            frame();
        }
    }
    void moveTo(QWidget* target, double sec = 0.6) { moveTo(target, target->rect().center(), sec); }

    void clickButton(QPushButton* b, double after = 1.2) {
        moveTo(b);
        b->setDown(true);
        frame(3);
        b->setDown(false);
        b->click();
        hold(after);
    }

    void clickCell(BoardWidget* board, int r, int c, double after = 0.7) {
        moveTo(board, board->cellCenter(r, c), 0.45);
        pressed_ = true;
        frame(2);
        pressed_ = false;
        QPoint pos = board->cellCenter(r, c);
        QMouseEvent press(QEvent::MouseButtonPress, pos, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(board, &press);
        hold(after);
    }

    void frame(int count = 1) { emit_(compose(), count); }

    // 设置了 CHESS_SHOT_DIR 时，把当前界面（不含光标和字幕）另存为报告用截图
    void snapshot(const QString& name) {
        QString dir = qEnvironmentVariable("CHESS_SHOT_DIR");
        if (dir.isEmpty()) return;
        QApplication::processEvents();
        stage_->grab().save(dir + "/" + name + ".png");
    }

    QWidget* stage_ = nullptr;

private:
    QProcess ff_;
    QString caption_;
    QPoint cursor_{W / 2, H / 2};
    bool pressed_ = false;

    void hover() {
        QWidget* w = stage_->childAt(cursor_);
        if (auto b = qobject_cast<BoardWidget*>(w)) {
            QMouseEvent mv(QEvent::MouseMove, b->mapFrom(stage_, cursor_), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
            QApplication::sendEvent(b, &mv);
        }
    }

    QImage compose() {
        QApplication::processEvents();
        QImage img(W, H, QImage::Format_RGB32);
        img.fill(QColor(60, 60, 64));
        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing);
        p.drawPixmap(0, 0, stage_->grab());
        // 光标
        QPolygonF arrow({{0, 0}, {0, 22}, {6, 17}, {10, 26}, {14, 24}, {10, 16}, {17, 16}});
        arrow.translate(cursor_);
        p.setPen(QPen(Qt::white, 1.5));
        p.setBrush(pressed_ ? QColor(200, 40, 40) : Qt::black);
        p.drawPolygon(arrow);
        // 字幕
        p.fillRect(0, H - BAR, W, BAR, QColor(20, 20, 24));
        p.setPen(Qt::white);
        p.setFont(QFont("PingFang SC", 21));
        p.drawText(QRect(30, H - BAR, W - 60, BAR), Qt::AlignVCenter | Qt::AlignLeft | Qt::TextWordWrap, caption_);
        return img;
    }

    void emit_(const QImage& img, int count) {
        for (int i = 0; i < count; i++) {
            ff_.write(reinterpret_cast<const char*>(img.constBits()), img.sizeInBytes());
            ff_.waitForBytesWritten(-1);
        }
    }
};

// 命令行客户端的“终端窗口”：把真实 ConsoleClient 的输出显示出来
class Terminal : public QPlainTextEdit {
public:
    Terminal() : client_(in_, out_) {
        setReadOnly(true);
        setFont(QFont("Menlo", 13));
        setStyleSheet("QPlainTextEdit{background:#1e1e1e; color:#d4d4d4; border:none; padding:10px;}");
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        client_.welcome();
        flush();
    }

    void type(Recorder& rec, const std::string& cmd) {
        appendRaw("> ");
        rec.frame(4);
        QString q = QString::fromStdString(cmd);
        for (QChar ch : q) {
            appendRaw(QString(ch));
            rec.frame(1);
        }
        rec.frame(3);
        appendRaw("\n");
        client_.handle(cmd);
        flush();
    }

private:
    std::istringstream in_;
    std::ostringstream out_;
    ConsoleClient client_;

    void appendRaw(const QString& s) {
        moveCursor(QTextCursor::End);
        insertPlainText(s);
        verticalScrollBar()->setValue(verticalScrollBar()->maximum());
    }
    void flush() {
        appendRaw(QString::fromStdString(out_.str()));
        out_.str("");
    }
};

static void guiDemo(Recorder& r, MainWindow& w) {
    const GuiView& v = w.view();
    BoardWidget* b = v.board;
    r.setStage(&w);

    r.caption("图形界面由建造者模式组装：左侧棋盘，右侧标题、新游戏、对局操作、状态、反馈和操作提示");
    r.snapshot("gui_empty");
    r.hold(4);
    r.caption("选择围棋、9 路棋盘，点击“开始”");
    r.moveTo(v.typeBox);
    r.hold(0.6);
    r.clickButton(v.start, 2);

    r.caption("鼠标点击交叉点落子，悬停时显示半透明预览，最后一手有标记；右侧显示轮次、手数、提子数和剩余悔棋次数");
    int capture[][2] = {{1, 2}, {2, 2}, {2, 1}, {6, 6}, {3, 2}, {6, 5}};
    for (auto& m : capture) r.clickCell(b, m[0], m[1]);
    r.caption("黑棋在 (3, 4) 落子，白棋 (3, 3) 没有气，被提走");
    r.clickCell(b, 2, 3, 2.5);
    r.snapshot("gui_capture");

    r.caption("不合法操作会给出红色错误提示：白棋下在 (3, 3) 属于自杀");
    r.clickCell(b, 2, 2, 2.5);
    r.snapshot("gui_suicide");
    r.caption("在已有棋子的位置落子同样被拒绝");
    r.clickCell(b, 1, 2, 2.2);

    r.caption("劫争：先摆出一个劫");
    int ko[][2] = {{6, 4}, {5, 1}, {5, 2}, {6, 0}, {6, 3}, {7, 1}, {7, 2}, {0, 8}, {6, 1}};
    for (auto& m : ko) r.clickCell(b, m[0], m[1], 0.45);
    r.caption("黑棋在 (7, 3) 提掉白棋一子");
    r.clickCell(b, 6, 2, 2);
    r.caption("白棋不能立即在 (7, 2) 提回，系统判定违反劫争规则");
    r.clickCell(b, 6, 1, 2.8);
    r.snapshot("gui_ko");

    r.caption("悔棋：每次撤销一步（备忘录模式恢复快照），每方每局最多 3 次，右侧剩余次数随之减少");
    r.clickButton(v.undo, 1.8);
    r.clickButton(v.undo, 2.2);
    r.snapshot("gui_undo");

    QString save = "demo_go.sav";
    r.caption("保存局面：写入存档文件 demo_go.sav");
    r.moveTo(v.save);
    w.saveTo(save);
    r.hold(2.5);

    r.caption("虚着：双方连续虚着后，系统按数子法（白贴 7.5 子）自动判定胜负");
    r.clickButton(v.pass, 1.2);
    r.clickButton(v.pass, 3.5);
    r.snapshot("gui_score");

    r.caption("读取存档：从 demo_go.sav 恢复到保存时的局面，可以继续对局");
    r.moveTo(v.load);
    w.loadFrom(save);
    r.snapshot("gui_load");
    r.hold(3);

    r.caption("操作提示可以隐藏和重新显示");
    r.clickButton(v.toggleHint, 2);
    r.snapshot("gui_hint_hidden");
    r.clickButton(v.toggleHint, 2);

    r.caption("投子认负：当前行棋方认输，对局立即结束");
    r.clickButton(v.resign, 3);
    r.snapshot("gui_resign");

    r.caption("对局结束后切换到五子棋、15 路棋盘（工厂模式按类型创建对象）");
    r.moveTo(v.typeBox);
    v.typeBox->setCurrentIndex(1);
    r.hold(0.8);
    r.moveTo(v.sizeBox);
    v.sizeBox->setValue(15);
    r.hold(0.8);
    r.clickButton(v.start, 1.5);

    r.caption("五子棋不允许虚着，“虚着”按钮自动变灰");
    r.moveTo(v.pass);
    r.hold(2);
    int gm[][2] = {{7, 7}, {6, 6}, {7, 8}, {6, 7}, {7, 9}, {6, 8}, {7, 6}};
    r.caption("双方交替落子");
    for (auto& m : gm) r.clickCell(b, m[0], m[1], 0.5);
    r.caption("黑棋已连成四子，操作提示中的落子建议提醒白棋防守");
    r.moveTo(v.hint);
    r.snapshot("gui_gomoku_hint");
    r.hold(3);
    r.caption("对局进行中点击“开始”会被拒绝，需要先认输或重新开始");
    r.clickButton(v.start, 2.8);
    r.snapshot("gui_start_error");
    r.caption("白棋防守 (8, 11)");
    r.clickCell(b, 7, 10, 1);
    r.caption("黑棋在 (8, 6) 连成五子，系统自动判定黑棋获胜");
    r.clickCell(b, 7, 5, 3.5);
    r.snapshot("gui_gomoku_win");
    r.caption("“重新开始”清空本局，可以再来一盘");
    r.clickButton(v.restart, 2.5);
}

static void cliDemo(Recorder& r, Terminal& t) {
    r.setStage(&t);
    r.hideCursor();
    std::string dir;
    struct Step {
        std::string cmd;
        QString caption;
        double hold;
    };
    std::vector<Step> steps = {
        {"start go 7", "命令行客户端与图形界面共用同一个后端。棋盘大小必须在 8~19 之间", 1.8},
        {"start chess 9", "不支持的棋类会提示可选类型", 1.8},
        {"start go 9", "开始 9 路围棋，界面显示棋盘、状态和可隐藏的操作提示", 2.5},
        {"place 3 3", "place 行 列 落子，[ ] 标出最后一手", 1.6},
        {"place 3 3", "落在已有棋子的位置：后端拒绝并说明原因", 1.6},
        {"place 3", "指令格式错误：客户端解析时就给出用法提示", 1.6},
        {"place 12 12", "坐标越界", 1.6},
        {"fly", "未知指令", 1.6},
        {"hint", "hint 隐藏操作提示", 2},
        {"hint", "再次输入 hint 重新显示", 2},
        {"undo", "悔棋次数限制：黑棋第 1 次悔棋", 1.2},
        {"place 5 5", "黑棋再落一子", 0.8},
        {"undo", "黑棋第 2 次悔棋", 1},
        {"place 5 5", "黑棋再落一子", 0.8},
        {"undo", "黑棋第 3 次悔棋", 1},
        {"place 5 5", "黑棋再落一子", 0.8},
        {"undo", "第 4 次悔棋超过限制，被拒绝", 2.2},
        {"save /no_such_dir/a.sav", "保存失败（目录不存在）会给出错误", 1.8},
        {"save " + dir + "cli.sav", "保存到文件", 1.6},
        {"load " + dir + "missing.sav", "读取不存在的文件", 1.6},
        {"resign", "白棋认输", 2},
        {"load " + dir + "cli.sav", "读取存档，恢复认输前的局面", 2.5},
        {"restart", "restart 重新开始本局", 1.6},
        {"start gomoku 8", "对局进行中不能直接开始新游戏", 1.8},
        {"resign", "认输结束对局", 1.4},
        {"start gomoku 8", "开始 8 路五子棋", 2},
        {"pass", "五子棋不允许虚着", 1.8},
        {"help", "help 列出全部指令", 3},
    };
    for (auto& s : steps) {
        r.caption(s.caption);
        t.type(r, s.cmd);
        r.hold(s.hold);
    }
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QString out = QFileInfo(argc > 1 ? argv[1] : "demo.mp4").absoluteFilePath();
    QDir().mkpath(QDir::tempPath() + "/chess_demo");
    QDir::setCurrent(QDir::tempPath() + "/chess_demo");

    MainWindow w;
    w.setFixedSize(W, H - BAR);
    w.show();
    Terminal t;
    t.setFixedSize(W, H - BAR);
    t.show();
    QApplication::processEvents();

    Recorder r(out);
    r.setStage(&w);
    r.card("棋类对战平台", "面向对象程序设计 · 大作业第一阶段演示\n\n孙秋延  2026214257", 4);
    r.card("一、图形界面（可选功能）", "鼠标完成全部操作 · 棋盘与棋子为图片绘制 · 显示逻辑与业务逻辑分离", 3);
    guiDemo(r, w);
    r.card("二、命令行界面", "键盘输入指令 · 每条指令都有反馈 · 异常输入给出错误提示", 3);
    cliDemo(r, t);
    r.card("演示结束", "围棋：提子 / 禁自杀 / 劫争 / 虚着 / 数子判胜负\n五子棋：连五获胜 / 下满平局\n"
                       "通用：开始 / 重开 / 悔棋（限次）/ 认输 / 存档 / 读档 / 操作提示",
           5);
    return 0;
}
