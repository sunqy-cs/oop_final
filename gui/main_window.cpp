#include "main_window.h"
#include <QFileDialog>
#include "../src/core/command.h"
#include "../src/core/go_game.h"

MainWindow::MainWindow() {
    QtUIBuilder builder;
    UIDirector::construct(builder);
    v_ = builder.result();
    setCentralWidget(v_.root);
    setWindowTitle("棋类对战平台");
    resize(1000, 700);

    connect(v_.board, &BoardWidget::cellClicked, this, &MainWindow::onCell);
    connect(v_.start, &QPushButton::clicked, this, &MainWindow::onStart);
    connect(v_.restart, &QPushButton::clicked, this, [this] { run(RestartCommand()); });
    connect(v_.pass, &QPushButton::clicked, this, [this] { run(PassCommand()); });
    connect(v_.undo, &QPushButton::clicked, this, [this] { run(UndoCommand()); });
    connect(v_.resign, &QPushButton::clicked, this, [this] { run(ResignCommand()); });
    connect(v_.save, &QPushButton::clicked, this, &MainWindow::onSave);
    connect(v_.load, &QPushButton::clicked, this, &MainWindow::onLoad);
    connect(v_.toggleHint, &QPushButton::clicked, this, &MainWindow::onToggleHint);

    showMessage({true, "欢迎！在右侧选择棋类和棋盘大小，点击“开始”"});
    refresh();
}

void MainWindow::run(const Command& cmd) {
    showMessage(cmd.execute(session_));
    refresh();
}

void MainWindow::onCell(int r, int c) { run(PlaceCommand(r, c)); }

void MainWindow::onStart() {
    run(StartCommand(v_.typeBox->currentData().toString().toStdString(), v_.sizeBox->value()));
}

void MainWindow::saveTo(const QString& file) { run(SaveCommand(file.toStdString())); }
void MainWindow::loadFrom(const QString& file) { run(LoadCommand(file.toStdString())); }

void MainWindow::onSave() {
    QString f = QFileDialog::getSaveFileName(this, "保存局面", "game.sav", "存档 (*.sav);;所有文件 (*)");
    if (!f.isEmpty()) saveTo(f);
}

void MainWindow::onLoad() {
    QString f = QFileDialog::getOpenFileName(this, "读取存档", "", "存档 (*.sav);;所有文件 (*)");
    if (!f.isEmpty()) loadFrom(f);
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
        t << "· 选择棋类（围棋/五子棋）和大小（8~19 路），点击“开始”" << "· 也可以点击“读取存档”继续之前的对局";
    } else if (session_.inProgress()) {
        t << "· 鼠标点击棋盘交叉点落子";
        if (session_.game()->allowsPass()) t << "· “虚着”放弃本手，双方连续虚着则数子判胜负";
        t << QString("· “悔棋”撤销上一步，每方每局最多 %1 次").arg(GameSession::kUndoLimit)
          << "· “认输”立即结束；“重新开始”清空本局" << "· “保存局面”/“读取存档”管理存档";
        t << "· 落子建议：" + QString::fromStdString(session_.game()->suggestMove());
    } else {
        t << "· 对局已结束，可点击“开始”新的一局，或“重新开始”" << "· 也可以“悔棋”回到结束前";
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
    if (g->isOver()) s << "<b>" + QString::fromStdString(session_.outcome()) + "</b>";
    else s << QString("轮到 <b>%1</b> 行棋").arg(QString::fromStdString(stoneName(g->current())));
    s << QString("已下 %1 手").arg(g->moveCount());
    if (auto go = dynamic_cast<const GoGame*>(g))
        s << QString("提子：黑 %1 · 白 %2").arg(go->captures(BLACK)).arg(go->captures(WHITE));
    s << QString("剩余悔棋：黑 %1 · 白 %2").arg(session_.undoLeft(BLACK)).arg(session_.undoLeft(WHITE));
    v_.status->setText(s.join("<br>"));
}
