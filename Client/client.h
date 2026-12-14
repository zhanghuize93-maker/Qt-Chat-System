#pragma once
#include <QtWidgets>
#include "../protocol.h"

class Client : public QWidget {
public:
    Client();
    ~Client() override;
private:
    void request(quint32 type,QJsonObject data={});
    void handle(quint32 type,QJsonObject data);
    void refresh(QString path);
    void startUpload();
    void pump();
    void resetUpload();
    QTcpSocket socket;
    quint32 pendingAuth=0;
    QJsonObject credentials;
    QLineEdit *account=new QLineEdit;
    QLineEdit *password=new QLineEdit;
    QLabel *status=new QLabel;
    QLabel *location=new QLabel;
    QListWidget *files=new QListWidget;
    QListWidget *users=new QListWidget;
    QWidget *login=new QWidget;
    QWidget *desk=new QWidget;
    QPushButton *uploadButton=nullptr;
    QString current,user;
    QFile file;
    qint64 remaining=0;
    bool sending=false;
};

