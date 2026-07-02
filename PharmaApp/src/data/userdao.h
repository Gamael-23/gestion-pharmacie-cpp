#ifndef USERDAO_H
#define USERDAO_H

#include <QString>
#include <QVector>

enum UserRole {
    RoleAdmin = 1,
    RoleCashier = 2
};

struct User {
    int id = 0;
    QString username;
    QString password;
    UserRole role = RoleCashier;
    QString createdAt;
};

class UserDAO {
public:
    static bool authenticate(const QString &username, const QString &password, User &outUser);
    static bool add(const User &u);
    static bool update(const User &u);
    static bool remove(int id);
    static QVector<User> getAll();
    static User getById(int id);
    static void ensureDefaultAccounts(); // ← NOM MIS À JOUR
};

#endif // USERDAO_H