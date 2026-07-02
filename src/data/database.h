#ifndef DATABASE_H
#define DATABASE_H

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QString>

class Database {
public:
    static bool initialize();
    static QSqlDatabase getConnection();
    static bool executeQuery(const QString &sql);
    static QString getLastError();

private:
    static QSqlDatabase db;
    static QString lastError;
};

#endif // DATABASE_H