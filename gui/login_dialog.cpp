#include "login_dialog.h"
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

LoginDialog::LoginDialog(AccountStore& store, QWidget* parent) : QDialog(parent), store_(store) {
    setWindowTitle("登录 / 注册");
    auto* layout = new QVBoxLayout(this);

    auto* form = new QFormLayout;
    user_ = new QLineEdit;
    pass_ = new QLineEdit;
    pass_->setEchoMode(QLineEdit::Password);
    form->addRow("用户名", user_);
    form->addRow("密码", pass_);
    layout->addLayout(form);

    message_ = new QLabel("输入用户名和密码后登录；没有账号请点击“注册”");
    message_->setWordWrap(true);
    message_->setStyleSheet("color:#555; font-size:13px;");
    layout->addWidget(message_);

    auto* buttons = new QDialogButtonBox;
    auto* loginBtn = buttons->addButton("登录", QDialogButtonBox::AcceptRole);
    auto* registerBtn = buttons->addButton("注册", QDialogButtonBox::ActionRole);
    buttons->addButton("取消", QDialogButtonBox::RejectRole);
    layout->addWidget(buttons);
    loginBtn->setDefault(true);

    connect(loginBtn, &QPushButton::clicked, this, &LoginDialog::doLogin);
    connect(registerBtn, &QPushButton::clicked, this, &LoginDialog::doRegister);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

QString LoginDialog::username() const { return acceptedUser_; }

void LoginDialog::doRegister() {
    Result r = store_.registerAccount(user_->text().toStdString(), pass_->text().toStdString());
    message_->setText(QString::fromStdString(r.message));
    message_->setStyleSheet(r.ok ? "color:#1d6b2f; font-size:13px;" : "color:#b3261e; font-size:13px;");
}

void LoginDialog::doLogin() {
    Account* a = nullptr;
    Result r = store_.login(user_->text().toStdString(), pass_->text().toStdString(), &a);
    if (!r.ok) {
        message_->setText(QString::fromStdString(r.message));
        message_->setStyleSheet("color:#b3261e; font-size:13px;");
        return;
    }
    acceptedUser_ = user_->text();
    accept();
}
