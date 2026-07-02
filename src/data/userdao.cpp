#include "userdao.h"
#include "database.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QSqlRecord>

// Helper pour mapper une ligne SQL vers User (sécurisé)
static User mapRow(QSqlQuery &q) {
    User u;
    u.id = q.value("id").toInt();
    u.username = q.value("username").toString();
    u.password = q.value("password").toString();  // ⚠️ En prod, utiliser un hash !
    u.role = static_cast<UserRole>(q.value("role").toInt());

    // ✅ Sécurisé : created_at peut ne pas exister
    int idx = q.record().indexOf("created_at");
    u.createdAt = (idx >= 0) ? q.value("created_at").toString() : QString();

    return u;
}

// ✅ Helper pour vérifier si une colonne existe dans une table
static bool columnExists(const QString &table, const QString &column) {
    QSqlQuery check(Database::getConnection());
    if (check.exec(QString("PRAGMA table_info(%1)").arg(table))) {
        while (check.next()) {
            if (check.value("name").toString() == column) return true;
        }
    }
    return false;
}

void UserDAO::ensureDefaultAccounts() {
    QSqlQuery q(Database::getConnection());

    // 1. Créer la table si elle n'existe pas
    QString createTable = "CREATE TABLE IF NOT EXISTS users ("
                          "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                          "username TEXT UNIQUE NOT NULL, "
                          "password TEXT NOT NULL, "
                          "role INTEGER NOT NULL DEFAULT 2)";  // ← created_at retiré (géré par migration)

    if (!q.exec(createTable)) {
        qWarning() << "[UserDAO] Erreur création table users:" << q.lastError().text();
        return;
    }

    // 2. ✅ MIGRATION : Ajouter created_at si manquant
    if (!columnExists("users", "created_at")) {
        QSqlQuery migrate(Database::getConnection());
        // SQLite : ALTER TABLE sans DEFAULT fonctionnel, puis UPDATE
        if (migrate.exec("ALTER TABLE users ADD COLUMN created_at TEXT")) {
            migrate.exec("UPDATE users SET created_at = datetime('now') WHERE created_at IS NULL");
            qDebug() << "[UserDAO] ✅ Colonne 'created_at' ajoutée";
        }
    }

    // 3. Créer Admin s'il n'existe pas
    q.prepare("SELECT COUNT(*) FROM users WHERE role = :role");
    q.bindValue(":role", RoleAdmin);
    if (q.exec() && q.next() && q.value(0).toInt() == 0) {
        User admin;
        admin.username = "admin";
        admin.password = "admin";
        admin.role = RoleAdmin;
        if (add(admin)) {
            qInfo() << "[UserDAO] ✅ Compte Admin créé (admin / admin)";
        }
    }

    // 4. Créer Caissier s'il n'existe pas
    q.prepare("SELECT COUNT(*) FROM users WHERE role = :role");
    q.bindValue(":role", RoleCashier);
    if (q.exec() && q.next() && q.value(0).toInt() == 0) {
        User cashier;
        cashier.username = "caissier";
        cashier.password = "caissier";
        cashier.role = RoleCashier;
        if (add(cashier)) {
            qInfo() << "[UserDAO] ✅ Compte Caissier créé (caissier / caissier)";
        }
    }
}

bool UserDAO::authenticate(const QString &username, const QString &password, User &outUser) {
    QSqlQuery q(Database::getConnection());
    q.prepare("SELECT * FROM users WHERE username = :username AND password = :password");
    q.bindValue(":username", username);
    q.bindValue(":password", password);

    if (q.exec() && q.next()) {
        outUser = mapRow(q);  // ✅ mapRow gère created_at optionnel
        qInfo() << "[UserDAO] Authentification réussie pour:" << username;
        return true;
    }

    // Ne pas logger l'échec en warning pour éviter le spam en prod
    // qWarning() << "[UserDAO] Échec authentification pour:" << username;
    return false;
}

bool UserDAO::add(const User &u) {
    QSqlQuery q(Database::getConnection());
    // ✅ Inclure created_at avec valeur par défaut SQLite
    q.prepare("INSERT INTO users (username, password, role, created_at) "
              "VALUES (:username, :password, :role, datetime('now'))");
    q.bindValue(":username", u.username);
    q.bindValue(":password", u.password);
    q.bindValue(":role", static_cast<int>(u.role));

    if (!q.exec()) {
        qWarning() << "[UserDAO] Erreur ajout utilisateur:" << q.lastError().text();
        return false;
    }
    return true;
}

bool UserDAO::update(const User &u) {
    QSqlQuery q(Database::getConnection());
    // ✅ Ne pas mettre à jour created_at (garder la date de création originale)
    q.prepare("UPDATE users SET username=:username, password=:password, role=:role WHERE id=:id");
    q.bindValue(":id", u.id);
    q.bindValue(":username", u.username);
    q.bindValue(":password", u.password);
    q.bindValue(":role", static_cast<int>(u.role));

    if (!q.exec()) {
        qWarning() << "[UserDAO] Erreur modification utilisateur:" << q.lastError().text();
        return false;
    }
    return true;
}

bool UserDAO::remove(int id) {
    QSqlQuery q(Database::getConnection());

    // Empêcher la suppression du dernier admin
    q.prepare("SELECT COUNT(*) FROM users WHERE role = :role");
    q.bindValue(":role", RoleAdmin);
    if (q.exec() && q.next() && q.value(0).toInt() <= 1) {
        User currentUser = getById(id);
        if (currentUser.role == RoleAdmin) {
            qWarning() << "[UserDAO] Impossible de supprimer le dernier administrateur";
            return false;
        }
    }

    q.prepare("DELETE FROM users WHERE id=:id");
    q.bindValue(":id", id);

    if (!q.exec()) {
        qWarning() << "[UserDAO] Erreur suppression utilisateur:" << q.lastError().text();
        return false;
    }
    return true;
}

QVector<User> UserDAO::getAll() {
    QVector<User> list;
    QSqlQuery q(Database::getConnection());
    if (q.exec("SELECT * FROM users ORDER BY username")) {
        while (q.next()) {
            list.append(mapRow(q));  // ✅ mapRow gère created_at optionnel
        }
    } else {
        qWarning() << "[UserDAO] Erreur getAll:" << q.lastError().text();
    }
    return list;
}

User UserDAO::getById(int id) {
    QSqlQuery q(Database::getConnection());
    q.prepare("SELECT * FROM users WHERE id=:id");
    q.bindValue(":id", id);

    if (q.exec() && q.next()) {
        return mapRow(q);  // ✅ mapRow gère created_at optionnel
    }
    return User{};
}