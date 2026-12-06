#include "replay_window.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QTimer>
#include <QVBoxLayout>
#include "board_widget.h"

ReplayWindow::ReplayWindow(const QString& file, QWidget* parent) : QDialog(parent) {
    setWindowTitle("录像回放");
    resize(760, 720);
    rp_ = std::make_unique<ReplaySession>();

    auto* layout = new QVBoxLayout(this);
    label_ = new QLabel;
    label_->setStyleSheet("font-size:15px; font-weight:bold;");
    layout->addWidget(label_);

    board_ = new BoardWidget;
    layout->addWidget(board_, 1);

    slider_ = new QSlider(Qt::Horizontal);
    layout->addWidget(slider_);

    auto* row = new QHBoxLayout;
    auto* first = new QPushButton("|<");
    auto* prev = new QPushButton("< 上一步");
    auto* play = new QPushButton("自动播放");
    auto* next = new QPushButton("下一步 >");
    auto* last = new QPushButton(">|");
    row->addWidget(first);
    row->addWidget(prev);
    row->addWidget(play);
    row->addWidget(next);
    row->addWidget(last);
    layout->addLayout(row);

    message_ = new QLabel;
    message_->setWordWrap(true);
    message_->setStyleSheet("color:#555; font-size:13px;");
    layout->addWidget(message_);

    timer_ = new QTimer(this);
    timer_->setInterval(600);
    connect(timer_, &QTimer::timeout, this, [this] {
        if (rp_->index() + 1 >= rp_->frameCount()) {
            timer_->stop();
            return;
        }
        goTo(rp_->index() + 1);
    });

    Result r = rp_->open(file.toStdString());
    if (!r.ok) {
        message_->setText(QString::fromStdString(r.message));
        slider_->setEnabled(false);
        return;
    }
    slider_->setRange(0, rp_->frameCount() - 1);
    slider_->setValue(0);
    connect(slider_, &QSlider::valueChanged, this, &ReplayWindow::goTo);
    connect(first, &QPushButton::clicked, this, [this] { goTo(0); });
    connect(last, &QPushButton::clicked, this, [this] { goTo(rp_->frameCount() - 1); });
    connect(prev, &QPushButton::clicked, this, [this] { step(-1); });
    connect(next, &QPushButton::clicked, this, [this] { step(1); });
    connect(play, &QPushButton::clicked, this, &ReplayWindow::toggleAutoPlay);
    refresh("");
}

void ReplayWindow::goTo(int index) {
    if (!rp_ || rp_->frameCount() == 0) return;
    Result r = rp_->seek(index);
    if (slider_->value() != rp_->index()) slider_->setValue(rp_->index());
    refresh(r.message);
}

void ReplayWindow::step(int delta) { goTo(rp_->index() + delta); }

void ReplayWindow::toggleAutoPlay() {
    if (timer_->isActive()) timer_->stop();
    else timer_->start();
}

void ReplayWindow::refresh(const std::string& message) {
    board_->setGame(rp_->game());
    label_->setText(QString::fromStdString(rp_->title()) + "    " + QString::fromStdString(message));
    if (rp_->game() && rp_->game()->isOver()) {
        Stone w = rp_->game()->winner();
        message_->setText(QString("终局：") + (w == EMPTY ? "平局" : QString::fromStdString(stoneName(w)) + "获胜"));
    } else {
        message_->setText(QString("共 %1 帧，当前第 %2 帧（0 为开局）")
                              .arg(rp_->frameCount())
                              .arg(rp_->index()));
    }
}
