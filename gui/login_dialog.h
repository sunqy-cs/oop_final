#pragma once
#include <QDialog>
#include "../src/core/account.h"

class QLineEdit;
class QLabel;

// 登录 / 注册对话框：账号存在本地账户文件中，成功后返回用户名
class LoginDialog : public QDialog {
    Q_OBJECT
public:
    explicit LoginDialog(AccountStore& store, QWidget* parent = nullptr);
    QString username() const;

private slots:
    void doLogin();
    void doRegister();

private:
    AccountStore& store_;
    QLineEdit* user_ = nullptr;
    QLineEdit* pass_ = nullptr;
    QLabel* message_ = nullptr;
    QString acceptedUser_;
};
