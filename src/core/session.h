#ifndef SESSION_H
#define SESSION_H

#include <QObject>
#include "data/userdao.h"

class Session : public QObject {
    Q_OBJECT
public:
    explicit Session(QObject *parent = nullptr);
    static Session& instance();

    bool login(const QString &username, const QString &password);
    void logout();
    bool isLoggedIn() const;
    User getCurrentUser() const;
    bool isAdmin() const;  // ← Cette fonction existe-t-elle ?

private:
    bool m_loggedIn;
    User m_currentUser;
};

#endif // SESSION_H