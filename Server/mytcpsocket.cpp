#include "mytcpsocket.h"
using namespace Wire;

MyTcpSocket::MyTcpSocket(QTcpSocket *s,Service &state)
    : QObject(s),socket(s),service(state) {
    s->setReadBufferSize(Limit+sizeof(Header));
    connect(s,&QTcpSocket::disconnected,this,[this] {
        if (!user.isEmpty()) service.online.remove(user);
        socket->deleteLater();
    });
    connect(s,&QTcpSocket::readyRead,this,[this] {
        receive(*socket,[this](quint32 type,QJsonObject data,const QByteArray &body) {
            process(type,data,body);
        });
    });
}

void MyTcpSocket::reply(quint32 type,bool ok,QJsonObject data) {
    data["ok"]=ok;
    send(*socket,type+1,encode(data));
}

static bool validName(QString name) {
    static const QRegularExpression invalid(R"([\\/:*?"<>|\x00-\x1f])");
    static const QRegularExpression device(
        R"(^(CON|PRN|AUX|NUL|COM[0-9]|LPT[0-9]) *(\.|$))",
        QRegularExpression::CaseInsensitiveOption);
    return !name.isEmpty() && name.size()<=255 && !name.endsWith('.') &&
           !name.endsWith(' ') && !name.contains(invalid) && !name.contains(device);
}

// Only existing subdirectories of the authenticated account are navigable.
QString MyTcpSocket::resolve(QString relative) {
    QString path=home;
    if (relative.isEmpty()) return path;
    if (relative.size()>4096) return {};
    for (const auto &part:relative.split('/')) {
        if (!validName(part)) return {};
        path+="/"+part;
        QFileInfo info(path);
        if (!info.isDir() || info.isSymLink() ||
            !info.canonicalFilePath().startsWith(home+"/",Qt::CaseInsensitive)) return {};
    }
    return path;
}

void MyTcpSocket::process(quint32 type,QJsonObject data,const QByteArray &body) {
    const QString name=data.value("name").toString();
    if (type==Register || type==Login) {
        if (!user.isEmpty() || service.online.contains(name)) return reply(type,false);
        int id=service.db.authenticate(name,data.value("password").toString(),type==Register);
        if (!id || type==Register) return reply(type,id!=0);
        QString path=service.root.filePath(QString::number(id));
        if (!QDir().mkpath(path) || QFileInfo(path).isSymLink()) return reply(type,false);
        home=QDir(path).canonicalPath();
        if (home.isEmpty()) return reply(type,false);
        user=name;
        service.online.insert(user,this);
        return reply(type,true,{{"name",user}});
    }
    if (user.isEmpty()) return reply(type,false);
    if (type==Online)
        return reply(type,true,{{"users",QJsonArray::fromStringList(service.online.keys())}});
    if (type==Find)
        return reply(type,true,{{"status",service.online.contains(name)?1:service.db.exists(name)?0:-1}});
    if (type==Cancel) {
        upload.reset();
        return reply(type,true);
    }
    if (type==Chunk) {
        bool ok=upload && !body.isEmpty() && body.size()<=remaining &&
                upload->write(body)==body.size();
        if (ok) {
            remaining-=body.size();
            if (remaining) return;
            ok=upload->commit();
        }
        upload.reset();
        return reply(type,ok);
    }
    if (type==Accept) {
        auto offer=offers.take(data.value("id").toString());
        auto sender=service.online.value(offer.sender);
        if (!sender) return reply(type,false);
        QFileInfo source(offer.path);
        bool ok=data.value("accept").toBool() && source.isFile() && !source.isSymLink()
            && source.canonicalFilePath().startsWith(sender->home+"/",Qt::CaseInsensitive)
            && QFile::copy(offer.path,home+"/"+source.fileName());
        sender->reply(Accept,ok);
        return reply(type,ok);
    }
    const QString relative=data.value("path").toString();
    const QString dir=resolve(relative);
    if (dir.isEmpty()) return reply(type,false);
    if (type==List) {
        QJsonArray entries;
        QDir directory(dir);
        if (!directory.isReadable()) return reply(type,false);
        for (const auto &f:directory.entryInfoList(QDir::Files|QDir::Dirs|
                QDir::NoDotAndDotDot|QDir::NoSymLinks,QDir::DirsFirst|QDir::Name)) {
            entries.append(QJsonObject{{"name",f.fileName()},{"dir",f.isDir()}});
            if (entries.size()>10000) return reply(type,false);
        }
        return reply(type,true,{{"entries",entries},{"path",relative}});
    }
    QString path=dir+"/"+name;
    QFileInfo info(path);
    if (!validName(name) || info.isSymLink()) return reply(type,false);
    switch (type) {
    case Mkdir: return reply(type,QDir().mkdir(path));
    case Remove: return reply(type,info.isDir()?QDir().rmdir(path):QFile::remove(path));
    case Rename: {
        QString target=data.value("target").toString();
        return reply(type,validName(target) && !QFileInfo(dir+"/"+target).isSymLink()
                     && QDir().rename(path,dir+"/"+target));
    }
    case Upload: {
        bool valid;
        qint64 size=data.value("size").toString().toLongLong(&valid);
        if (upload || !valid || size<0 || info.exists()) return reply(type,false);
        upload.reset(new QSaveFile(path));
        remaining=size;
        bool ok=upload->open(QIODevice::WriteOnly);
        if (!remaining && ok) ok=upload->commit();
        if (!ok || !remaining) upload.reset();
        return reply(type,ok);
    }
    case Share: {
        auto peer=service.online.value(data.value("to").toString());
        if (!info.isFile() || !peer || peer==this || peer->offers.size()>=64)
            return reply(type,false);
        QString id=QUuid::createUuid().toString();
        peer->offers.insert(id,{user,path});
        send(*peer->socket,Offer,encode({{"id",id},{"name",name},{"from",user}}));
        return reply(type,true);
    }
    default: socket->abort();
    }
}
