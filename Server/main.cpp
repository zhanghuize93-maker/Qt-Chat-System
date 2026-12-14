#include "mytcpsocket.h"
#include <QTcpServer>
#include <QApplication>
#include <QLabel>

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    Wire::Config cfg;
    Service service;
    QTcpServer server;
    if (!cfg.load(":/server.config") || cfg.root.isEmpty() ||
        !QDir().mkpath(cfg.root) || !service.db.open() ||
        !server.listen(cfg.address,cfg.port)) {
        qCritical()<<"无法启动，请检查配置、目录、数据库和端口" << server.errorString();
        return 1;
    }
    service.root=QDir(cfg.root);
    QObject::connect(&server,&QTcpServer::newConnection,&server,[&] {
        while (server.hasPendingConnections())
            new MyTcpSocket(server.nextPendingConnection(),service);
    });
    QLabel status(QString("正在监听 %1:%2\n文件目录  %3")
        .arg(cfg.address.toString()).arg(cfg.port).arg(service.root.absolutePath()));
    status.setTextFormat(Qt::PlainText);
    status.setWindowTitle("文件服务器");
    status.setMargin(24);
    status.show();
    return app.exec();
}
