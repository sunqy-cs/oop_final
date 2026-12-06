#include "main_window.h"
#include <QFileDialog>
#include <QInputDialog>
#include <QTimer>
#include "../src/core/ai_strategy.h"
#include "../src/core/command.h"
#include "../src/core/go_game.h"
#include "login_dialog.h"
#include "replay_window.h"

MainWindow::MainWindow() {
    QtUIBuilder builder;
    UIDirector::construct(builder);
    v_ = builder.result();
    setCentralWidget(v_.root);
    setWindowTitle("棋类对战平台");
    resize(1100, 740);
    session_.setAccountStore(&accounts_);

    connect(v_.board, &BoardWidget::cellClicked, this, &MainWindow::onCell);
    connect(v_.start, &QPushButton::clicked, this, &MainWindow::onStart);
    connect(v_.restart, &QPushButton::clicked, this, [this] { run(RestartCommand(), "restart"); });
    connect(v_.pass, &QPushButton::clicked, this, [this] { run(PassCommand(), "pass"); });
    connect(v_.undo, &QPushButton::clicked, this, [this] { run(UndoCommand()); });  // 悔棋不对局同步
    connect(v_.resign, &QPushButton::clicked, this, [this] { run(ResignCommand(), "resign"); });
    connect(v_.save, &QPushButton::clicked, this, &MainWindow::onSave);
    connect(v_.load, &QPushButton::clicked, this, &MainWindow::onLoad);
    connect(v_.replay, &QPushButton::clicked, this, &MainWindow::onReplay);
    connect(v_.toggleHint, &QPushButton::clicked, this, &MainWindow::onToggleHint);
    connect(v_.loginBlack, &QPushButton::clicked, this, [this] { onLogin(BLACK); });
    connect(v_.loginWhite, &QPushButton::clicked, this, [this] { onLogin(WHITE); });
    connect(v_.typeBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onTypeChanged);

    net_ = new NetworkClient(this);
    connect(v_.hostBtn, &QPushButton::clicked, this, &MainWindow::onHost);
    connect(v_.joinBtn, &QPushButton::clicked, this, &MainWindow::onJoin);
    connect(v_.disconnectBtn, &QPushButton::clicked, this, &MainWindow::onDisconnect);
    connect(net_, &NetworkClient::status, this, [this](const QString& t) {
        v_.netLabel->setText(t);
        showMessage({true, t.toStdString()});
    });
    connect(net_, &NetworkClient::connected, this, [this](Stone color) {
        localColor_ = color;
        v_.netLabel->setText(color == BLACK ? "已连接：你执黑" : "已连接：你执白");
    });
    connect(net_, &NetworkClient::lineReceived, this, [this](const QString& line) {
        std::string err;
        auto cmd = CommandParser::parse(line.toStdString(), err);
        if (!cmd) return;
        applyingRemote_ = true;
        run(*cmd);
        applyingRemote_ = false;
    });

    showMessage({true, "欢迎！选择棋类、棋盘大小和双方身份，点击“开始”"});
    refresh();
}

bool MainWindow::myTurn() const {
    if (!net_->isConnected()) return true;
    const Game* g = session_.game();
    return g && g->current() == localColor_;
}

void MainWindow::run(const Command& cmd, const std::string& wire) {
    showMessage(cmd.execute(session_));
    refresh();
    // 本地操作成功后同步给对手；对手发来的指令不再回传，避免循环
    if (!applyingRemote_ && !wire.empty() && net_->isConnected()) net_->send(wire);
    scheduleAI();
}

void MainWindow::onCell(int r, int c) {
    if (session_.inProgress() && session_.isAI(session_.game()->current())) {
        showMessage({false, "现在轮到 AI 行棋，请稍候"});
        return;
    }
    if (!myTurn()) {
        showMessage({false, "联机对战：还没轮到你落子"});
        return;
    }
    run(PlaceCommand(r, c), "place " + std::to_string(r + 1) + " " + std::to_string(c + 1));
}

void MainWindow::applyPlayers() {
    auto seat = [this](Stone s, QComboBox* box) {
        PlayerInfo p;
        QString kind = box->currentData().toString();
        if (kind == "ai1" || kind == "ai2") {
            p.kind = PlayerKind::AI;
            p.ai = makeAI(kind == "ai1" ? 1 : 2);
        } else if (!seats_[s].empty()) {
            p.kind = PlayerKind::Account;
            p.name = seats_[s];
        }
        session_.setPlayer(s, p);
    };
    seat(BLACK, v_.blackBox);
    seat(WHITE, v_.whiteBox);
}

void MainWindow::onLogin(Stone side) {
    LoginDialog dlg(accounts_, this);
    if (dlg.exec() != QDialog::Accepted) return;
    seats_[side] = dlg.username().toStdString();
    QPushButton* btn = side == BLACK ? v_.loginBlack : v_.loginWhite;
    btn->setText("已登录：" + dlg.username());
    showMessage({true, "已登录 " + seats_[side] + "，开始对局后计入其战绩"});
}

void MainWindow::onStart() {
    if (net_->isConnected() && localColor_ != BLACK) {
        showMessage({false, "联机对战中由房主（黑方）开始游戏"});
        return;
    }
    applyPlayers();
    std::string type = v_.typeBox->currentData().toString().toStdString();
    int size = v_.sizeBox->value();
    if (net_->isConnected()) {
        // 联机时双方都是玩家；AI 与联机不能同时使用
        session_.setPlayer(BLACK, PlayerInfo{});
        session_.setPlayer(WHITE, PlayerInfo{});
        run(StartCommand(type, size), "start " + type + " " + std::to_string(size) + " guest guest");
    } else {
        run(StartCommand(type, size));
    }
}

void MainWindow::onTypeChanged() {
    // 黑白棋推荐 8×8；其他棋类保持用户原来的选择
    if (v_.typeBox->currentData().toString() == "othello") v_.sizeBox->setValue(8);
}

void MainWindow::onHost() {
    net_->startHost(47777);
}

void MainWindow::onJoin() {
    bool ok = false;
    QString host = QInputDialog::getText(this, "加入房间", "房主 IP 地址（同一台电脑测试可填 127.0.0.1）",
                                         QLineEdit::Normal, "127.0.0.1", &ok);
    if (!ok || host.trimmed().isEmpty()) return;
    net_->join(host.trimmed(), 47777);
}

void MainWindow::onDisconnect() {
    net_->stop();
    localColor_ = EMPTY;
    v_.netLabel->setText("单机模式");
    showMessage({true, "已断开联机，回到单机模式"});
}

void MainWindow::scheduleAI() {
    if (session_.inProgress() && session_.isAI(session_.game()->current()))
        QTimer::singleShot(350, this, &MainWindow::aiStep);
}

void MainWindow::aiStep() {
    const Game* g = session_.game();
    if (!g || !session_.inProgress() || !session_.isAI(g->current())) return;
    auto move = session_.player(g->current()).ai->chooseMove(*g);
    if (move.first < 0) run(PassCommand());
    else run(PlaceCommand(move.first, move.second));
}

void MainWindow::saveTo(const QString& file) { run(SaveCommand(file.toStdString())); }
void MainWindow::loadFrom(const QString& file) { run(LoadCommand(file.toStdString())); }

void MainWindow::onSave() {
    QString f = QFileDialog::getSaveFileName(this, "保存局面与录像", "game.sav", "存档 (*.sav);;所有文件 (*)");
    if (!f.isEmpty()) saveTo(f);
}

void MainWindow::onLoad() {
    QString f = QFileDialog::getOpenFileName(this, "读取存档", "", "存档 (*.sav);;所有文件 (*)");
    if (!f.isEmpty()) loadFrom(f);
}

void MainWindow::onReplay() {
    QString f = QFileDialog::getOpenFileName(this, "打开录像", "", "存档 (*.sav);;所有文件 (*)");
    if (f.isEmpty()) return;
    ReplayWindow w(f, this);
    w.exec();
}

void MainWindow::onToggleHint() {
    hintOn_ = !hintOn_;
    showMessage({true, hintOn_ ? "已显示操作提示" : "已隐藏操作提示"});
    refresh();
}

void MainWindow::showMessage(const Result& r) {
    v_.message->setText(QString::fromStdString(r.message));
    v_.message->setStyleSheet(r.ok ? "font-size:14px; color:#1d6b2f;" : "font-size:14px; color:#b3261e; font-weight:bold;");
}

QString MainWindow::hintText() const {
    QStringList t;
    t << "<b>操作提示</b>";
    if (!session_.game()) {
        t << "· 选择棋类（围棋/五子棋/黑白棋）和大小，点击“开始”"
          << "· 双方可以是玩家、登录账号或 AI（一级随机 / 二级规则）"
          << "· AI 会自动落子，玩家-AI 与 AI-AI 对战都支持";
    } else if (session_.inProgress()) {
        t << "· 鼠标点击交叉点落子（黑白棋只能下在能夹住对方棋子的位置）";
        if (session_.game()->allowsPass()) t << "· “虚着”放弃本手";
        t << QString("· “悔棋”撤销上一步，每方每局最多 %1 次").arg(GameSession::kUndoLimit)
          << "· “认输”立即结束；“重新开始”清空本局"
          << "· “保存局面”会连同每一步的录像一起保存，“录像回放”可逐步观看";
        if (!session_.isAI(session_.game()->current()))
            t << "· 落子建议：" + QString::fromStdString(session_.game()->suggestMove());
    } else {
        t << "· 对局已结束，可点击“开始”新的一局，或“重新开始”"
          << "· 也可以“悔棋”回到结束前，或“录像回放”观看本局过程";
    }
    return t.join("<br>");
}

void MainWindow::refresh() {
    const Game* g = session_.game();
    v_.board->setGame(g);
    v_.hint->setVisible(hintOn_);
    v_.hint->setText(hintText());
    v_.toggleHint->setText(hintOn_ ? "隐藏提示" : "显示提示");
    v_.pass->setEnabled(g && g->allowsPass());

    if (!g) {
        v_.header->setText("棋类对战平台");
        v_.status->setText("当前没有对局");
        return;
    }
    v_.header->setText(QString("%1  %2×%2").arg(QString::fromStdString(g->displayName())).arg(g->size()));
    QStringList s;
    s << QString("黑方：%1    白方：%2")
             .arg(QString::fromStdString(session_.playerLabel(BLACK)))
             .arg(QString::fromStdString(session_.playerLabel(WHITE)));
    if (g->isOver()) s << "<b>" + QString::fromStdString(session_.outcome()) + "</b>";
    else s << QString("轮到 <b>%1</b> 行棋").arg(QString::fromStdString(stoneName(g->current())));
    s << QString("已下 %1 手").arg(g->moveCount());
    if (auto go = dynamic_cast<const GoGame*>(g))
        s << QString("提子：黑 %1 · 白 %2").arg(go->captures(BLACK)).arg(go->captures(WHITE));
    s << QString("剩余悔棋：黑 %1 · 白 %2").arg(session_.undoLeft(BLACK)).arg(session_.undoLeft(WHITE));
    v_.status->setText(s.join("<br>"));
}
