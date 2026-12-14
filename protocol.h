#pragma once
#include <QTcpSocket>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <cstring>

namespace Wire {
// Request ids are odd. The corresponding response uses id + 1.
enum Type : quint32 { Register=1001, Login=1003, Find=1005, Online=1007,
    List=1009, Mkdir=1011, Remove=1013, Rename=1015, Upload=1017,
    Chunk=1019, Share=1021, Accept=1023, Offer=1025, Cancel=1027 };
struct Header {
    quint32 total, type, length;
    char reserved[64];
};
static_assert(sizeof(Header)==76, "Unexpected PDU layout");
constexpr int Limit=4*1024*1024;
constexpr int Block=64*1024;

inline QByteArray encode(QJsonObject object) {
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

inline void send(QTcpSocket &socket, quint32 type, const QByteArray &body) {
    if (body.size()>Limit || socket.bytesToWrite()>2*Limit) {
        socket.abort();
        return;
    }
    Header h={quint32(sizeof(Header)+body.size()),type,quint32(body.size()),{}};
    QByteArray packet(reinterpret_cast<const char*>(&h),sizeof h);
    packet.append(body);
    if (socket.write(packet)!=packet.size()) socket.abort();
}

// Peek until a full frame arrives. Consume it before invoking UI callbacks.
template<typename Handler>
void receive(QTcpSocket &socket, Handler handle) {
    Header h;
    while (socket.peek(reinterpret_cast<char*>(&h),sizeof h)==sizeof h) {
        if (h.length>Limit || h.total!=sizeof h+h.length ||
            (h.type==Chunk && h.length>Block)) {
            socket.abort();
            return;
        }
        if (socket.bytesAvailable()<h.total) return;
        socket.read(sizeof h);
        QByteArray body=socket.read(h.length);
        QJsonDocument doc;
        if (h.type!=Chunk) {
            doc=QJsonDocument::fromJson(body);
            if (!doc.isObject()) { socket.abort(); return; }
        }
        handle(h.type,doc.object(),body);
    }
}

struct Config {
    QHostAddress address;
    quint16 port=0;
    QString root;
    bool load(QString path) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) return false;
        const QString host=QString::fromUtf8(file.readLine()).trimmed();
        port=file.readLine().trimmed().toUShort();
        root=QString::fromUtf8(file.readLine()).trimmed();
        return port && address.setAddress(host);
    }
};
}
