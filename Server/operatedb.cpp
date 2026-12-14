#include "operatedb.h"
#include <QtNetwork/qpassworddigestor.h>

bool OperateDB::open() {
    db.setDatabaseName("user.db");
    return db.open() && QSqlQuery().exec(
        "CREATE TABLE IF NOT EXISTS accounts (id INTEGER PRIMARY KEY,"
        "name TEXT UNIQUE NOT NULL,salt BLOB NOT NULL,digest BLOB NOT NULL)");
}

bool OperateDB::exists(QString name) {
    QSqlQuery q(db);
    q.prepare("SELECT 1 FROM accounts WHERE name=?");
    q.addBindValue(name);
    return q.exec() && q.next();
}

int OperateDB::authenticate(QString name, QString password, bool create) {
    if (name.trimmed()!=name || name.isEmpty() || name.size()>32 ||
        password.isEmpty() || password.size()>128) return 0;
    QSqlQuery q(db);
    QByteArray salt;
    if (create) {
        salt=QUuid::createUuid().toRfc4122();
    } else {
        q.prepare("SELECT id,salt,digest FROM accounts WHERE name=?");
        q.addBindValue(name);
        if (!q.exec() || !q.next()) return 0;
        salt=q.value(1).toByteArray();
    }
    const auto hash=QPasswordDigestor::deriveKeyPbkdf2(
        QCryptographicHash::Sha256,password.toUtf8(),salt,100000,32);
    if (hash.isEmpty()) return 0;
    if (!create) return q.value(2).toByteArray()==hash ? q.value(0).toInt() : 0;
    q.prepare("INSERT INTO accounts(name,salt,digest) VALUES(?,?,?)");
    q.addBindValue(name);
    q.addBindValue(salt);
    q.addBindValue(hash);
    return q.exec() ? q.lastInsertId().toInt() : 0;
}
