#pragma once
#include "../protocol.h"
#include "operatedb.h"
#include <memory>

class MyTcpSocket;
struct Service {
    OperateDB db;
    QDir root;
    QMap<QString,MyTcpSocket*> online;
};

class MyTcpSocket : public QObject {
public:
    MyTcpSocket(QTcpSocket *socket,Service &service);
private:
    void process(quint32 type,QJsonObject data,const QByteArray &body);
    void reply(quint32 type,bool ok,QJsonObject data={});
    QString resolve(QString relative);
    QTcpSocket *socket;
    Service &service;
    QString user,home;
    std::unique_ptr<QSaveFile> upload;
    qint64 remaining=0;
    struct Invitation { QString sender,path; };
    QHash<QString,Invitation> offers;
};
