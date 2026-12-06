#include "network.h"
#include <QTcpServer>
#include <QTcpSocket>

NetworkClient::NetworkClient(QObject* parent) : QObject(parent) {}

NetworkClient::~NetworkClient() { stop(); }

bool NetworkClient::startHost(quint16 port) {
    stop();
    server_ = new QTcpServer(this);
    if (!server_->listen(QHostAddress::AnyIPv4, port)) {
        emit status("无法监听端口 " + QString::number(port) + "：" + server_->errorString());
        server_->deleteLater();
        server_ = nullptr;
        return false;
    }
    port_ = server_->serverPort();
    localColor_ = BLACK;
    connect(server_, &QTcpServer::newConnection, this, [this] {
        QTcpSocket* s = server_->nextPendingConnection();
        server_->close();
        attach(s);
    });
    emit status("房间已创建，端口 " + QString::number(port_) + "，等待对手连接……");
    return true;
}

bool NetworkClient::join(const QString& host, quint16 port) {
    stop();
    auto* s = new QTcpSocket(this);
    localColor_ = WHITE;
    port_ = port;
    connect(s, &QTcpSocket::connected, this, [this, s] {
        attach(s);
        send("color white");  // 告诉房主自己的颜色，便于日志排查
    });
    connect(s, &QTcpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
        emit status("连接失败：" + (socket_ ? socket_->errorString() : QString("地址不可达")));
    });
    s->connectToHost(host, port);
    emit status("正在连接 " + host + ":" + QString::number(port) + "……");
    return true;
}

void NetworkClient::attach(QTcpSocket* s) {
    socket_ = s;
    connect(socket_, &QTcpSocket::readyRead, this, &NetworkClient::onReadyRead);
    connect(socket_, &QTcpSocket::disconnected, this, [this] {
        emit status("对手已断开连接");
        stop();
    });
    emit connected(localColor_);
    emit status(localColor_ == BLACK ? "对手已连接，你执黑先行" : "已连接到房间，你执白");
}

bool NetworkClient::isConnected() const { return socket_ && socket_->state() == QAbstractSocket::ConnectedState; }

void NetworkClient::send(const std::string& line) {
    if (!isConnected()) return;
    socket_->write(QString::fromStdString(line + "\n").toUtf8());
    socket_->flush();
}

void NetworkClient::onReadyRead() {
    buffer_ += socket_->readAll();
    while (true) {
        int nl = buffer_.indexOf('\n');
        if (nl < 0) break;
        QByteArray line = buffer_.left(nl).trimmed();
        buffer_.remove(0, nl + 1);
        if (line.isEmpty()) continue;
        if (line.startsWith("color ")) continue;  // 握手信息
        emit lineReceived(QString::fromUtf8(line));
    }
}

void NetworkClient::stop() {
    if (socket_) {
        socket_->disconnect(this);
        socket_->abort();
        socket_->deleteLater();
        socket_ = nullptr;
    }
    if (server_) {
        server_->close();
        server_->deleteLater();
        server_ = nullptr;
    }
    buffer_.clear();
    localColor_ = EMPTY;
}
