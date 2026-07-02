#include <QApplication>
#include <QFile>
#include <QMessageBox>
#include <QCoreApplication>
#include <QDebug>
#include <QDialog>
#include <QSqlQuery>
#include <QSqlError>
#include <QFont>
#include <exception>
#include <QDate>

#include "ui/mainwindow.h"
#include "ui/loginwindow.h"
#include "data/database.h"
#include "core/session.h"
#include "data/userdao.h"

// Helper pour vérifier si une colonne existe
static bool columnExists(const QString &table, const QString &column) {
    QSqlQuery check(Database::getConnection());
    if (check.exec(QString("PRAGMA table_info(%1)").arg(table))) {
        while (check.next()) {
            if (check.value("name").toString() == column) return true;
        }
    }
    return false;
}

// Helper pour exécuter une migration en sécurité
static bool runMigration(const QString &sql, const QString &label) {
    QSqlQuery q(Database::getConnection());
    if (!q.exec(sql)) {
        qWarning() << "[MAIN] ❌ Échec migration" << label << ":" << q.lastError().text();
        return false;
    }
    qDebug() << "[MAIN] ✅ Migration:" << label;
    return true;
}

// ✅ Helper SPÉCIAL SQLite : ajoute une colonne TEXT avec initialisation
static bool addTextColumnWithDefault(const QString &table, const QString &column, const QString &defaultValue) {
    QSqlQuery q(Database::getConnection());

    // 1. Ajouter la colonne SANS default (SQLite limitation)
    QString alterSql = QString("ALTER TABLE %1 ADD COLUMN %2 TEXT").arg(table, column);
    if (!q.exec(alterSql)) {
        qWarning() << "[MAIN] ❌ Échec ajout colonne" << table << "." << column << ":" << q.lastError().text();
        return false;
    }

    // 2. Mettre à jour les lignes existantes avec la valeur par défaut
    QString updateSql = QString("UPDATE %1 SET %2 = :val WHERE %2 IS NULL").arg(table, column);
    q.prepare(updateSql);
    q.bindValue(":val", defaultValue);
    if (!q.exec()) {
        qWarning() << "[MAIN] ❌ Échec initialisation" << table << "." << column << ":" << q.lastError().text();
        return false;
    }

    qDebug() << "[MAIN] ✅ Colonne" << table << "." << column << "ajoutée et initialisée";
    return true;
}

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    // ========================================================================
    // ✅ FIX CRASH QT6 : Force une police valide globalement
    // ========================================================================
    app.setFont(QFont("Segoe UI", 10));
    qDebug() << ">>> [MAIN] Police globale définie (Fix QFont crash)";

    // ========================================================================
    // 1. INITIALISATION DB
    // ========================================================================
    if (!Database::initialize()) {
        qCritical() << "!!! [MAIN] ERREUR DB";
        return EXIT_FAILURE;
    }

    // ========================================================================
    // 2. MIGRATIONS TABLE PRODUCTS
    // ========================================================================
    qDebug() << ">>> [MAIN] Migration table products...";

    if (!columnExists("products", "type")) {
        runMigration("ALTER TABLE products ADD COLUMN type INTEGER DEFAULT 0", "products.type");
    }
    if (!columnExists("products", "tva_rate")) {
        runMigration("ALTER TABLE products ADD COLUMN tva_rate REAL DEFAULT 0.10", "products.tva_rate");
    }
    if (!columnExists("products", "category")) {
        runMigration("ALTER TABLE products ADD COLUMN category TEXT DEFAULT 'Autres'", "products.category");
    }
    if (!columnExists("products", "barcode")) {
        runMigration("ALTER TABLE products ADD COLUMN barcode TEXT DEFAULT ''", "products.barcode");
    }

    // ========================================================================
    // 3. MIGRATIONS TABLE SALES (pour les filtres période)
    // ========================================================================
    qDebug() << ">>> [MAIN] Migration table sales...";

    // ✅ Colonne 'sale_date' - version compatible SQLite
    if (!columnExists("sales", "sale_date")) {
        addTextColumnWithDefault("sales", "sale_date",
                                 QDate::currentDate().toString("yyyy-MM-dd hh:mm:ss"));
    }

    // ✅ Colonne 'total' si elle n'existe pas (sécurité)
    if (!columnExists("sales", "total")) {
        runMigration("ALTER TABLE sales ADD COLUMN total REAL DEFAULT 0.0", "sales.total");
    }

    // ========================================================================
    // 4. COMPTES PAR DÉFAUT
    // ========================================================================
    UserDAO::ensureDefaultAccounts();

    // ========================================================================
    // 5. CONFIGURATION & STYLE
    // ========================================================================
    app.setApplicationName("PharmaMarket Pro");
    app.setApplicationVersion("2.0.0");

    QString stylePath = QCoreApplication::applicationDirPath() + "/resources/style.qss";
    QFile styleFile(stylePath);
    if (styleFile.open(QIODevice::ReadOnly)) {
        app.setStyleSheet(styleFile.readAll());
        qDebug() << ">>> [MAIN] Style chargé depuis" << stylePath;
    } else {
        qWarning() << "[MAIN] ⚠️ Fichier style.qss non trouvé, style par défaut utilisé";
    }

    // ========================================================================
    // 6. LOGIN & LANCEMENT
    // ========================================================================
    LoginWindow login;
    if (login.exec() == QDialog::Accepted) {
        qDebug() << ">>> [MAIN] Login OK -> Création MainWindow";
        MainWindow w;
        w.show();
        return app.exec();
    }

    qDebug() << ">>> [MAIN] Login annulé -> Fermeture";
    return EXIT_SUCCESS;
}