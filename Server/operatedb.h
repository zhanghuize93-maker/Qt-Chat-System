#pragma once
#include <QtSql>

class OperateDB {
public:
    bool open();
    int authenticate(QString name, QString password, bool create);
    bool exists(QString name);
private:
    QSqlDatabase db=QSqlDatabase::addDatabase("QSQLITE");
};
