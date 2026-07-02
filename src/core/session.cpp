#include "session.h"
#include <QDebug>

Session::Session(QObject *parent) : QObject(parent), m_loggedIn(false) {
}

Session& Session::instance() {
    static Session instance;
    return instance;
}

bool Session::login(const QString &username, const QString &password) {
    User user;
    if (UserDAO::authenticate(username, password, user)) {
        m_loggedIn = true;
        m_currentUser = user;
        qInfo() << "[Session] Connecté:" << username << "| Rôle:" << (user.role == RoleAdmin ? "Admin" : "Caissier");
        return true;
    }
    return false;
}

void Session::logout() {
    m_loggedIn = false;
    m_currentUser = User{};
}

bool Session::isLoggedIn() const {
    return m_loggedIn;
}

User Session::getCurrentUser() const {
    return m_currentUser;
}

bool Session::isAdmin() const {
    return m_loggedIn && m_currentUser.role == RoleAdmin;  // ← Cette ligne est-elle présente ?
}