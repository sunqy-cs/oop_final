#pragma once
#include <QByteArray>
#include <QObject>
#include "../src/core/stone.h"

class QTcpServer;
class QTcpSocket;

// 局域网对战：一端创建房间等待连接（执黑），另一端加入（执白）。
// 通信协议就是命令行客户端的纯文本指令，逐行发送，双方各自在自己的
// GameSession 上执行，从而保持局面一致。
class NetworkClient : public QObject {
    Q_OBJECT
public:
    explicit NetworkClient(QObject* parent = nullptr);
    ~NetworkClient() override;

    bool startHost(quint16 port);                   // 本地执黑
    bool join(const QString& host, quint16 port);   // 本地执白
    bool isConnected() const;
    Stone localColor() const { return localColor_; }
    quint16 port() const { return port_; }

    void send(const std::string& line);
    void stop();

signals:
    void connected(Stone localColor);
    void lineReceived(const QString& line);
    void status(const QString& text);

private:
    QTcpServer* server_ = nullptr;
    QTcpSocket* socket_ = nullptr;
    QByteArray buffer_;
    Stone localColor_ = EMPTY;
    quint16 port_ = 0;

    void attach(QTcpSocket* s);
    void onReadyRead();
};
