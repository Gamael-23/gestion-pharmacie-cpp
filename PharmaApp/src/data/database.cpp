#include "database.h"
#include <QCoreApplication>
#include <QDebug>

QSqlDatabase Database::db;
QString Database::lastError;

bool Database::initialize() {
    db = QSqlDatabase::addDatabase("QSQLITE");
    QString dbPath = QCoreApplication::applicationDirPath() + "/pharma.db";
    db.setDatabaseName(dbPath);

    if (!db.open()) {
        lastError = db.lastError().text();
        qCritical() << "DB Open Error:" << lastError;
        return false;
    }

    // Activer les clés étrangères
    QSqlQuery pragma(db);
    pragma.exec("PRAGMA foreign_keys = ON");

    QSqlQuery query(db);
    bool success = true;

    // ========================================================================
    // Table Produits (MISE À JOUR : type + tva_rate)
    // ========================================================================
    success &= query.exec("CREATE TABLE IF NOT EXISTS products ("
                          "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                          "name TEXT NOT NULL UNIQUE, "
                          "quantity INTEGER DEFAULT 0 CHECK(quantity >= 0), "
                          "price REAL DEFAULT 0.0 CHECK(price >= 0), "
                          "expiry_date TEXT, "
                          "supplier TEXT, "
                          "barcode TEXT UNIQUE, "
                          "type INTEGER DEFAULT 0, "           // ✅ 0=Medicine, 1=Market
                          "tva_rate REAL DEFAULT 0.10)");       // ✅ TVA: 0.10 ou 0.20

    // ========================================================================
    // Table Ventes
    // ========================================================================
    success &= query.exec("CREATE TABLE IF NOT EXISTS sales ("
                          "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                          "date TEXT DEFAULT (datetime('now')), "
                          "total REAL DEFAULT 0.0, "
                          "payment_method TEXT DEFAULT 'Cash')");

    // ========================================================================
    // Table Détails Ventes
    // ========================================================================
    success &= query.exec("CREATE TABLE IF NOT EXISTS sale_items ("
                          "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                          "sale_id INTEGER, "
                          "product_id INTEGER, "
                          "quantity INTEGER CHECK(quantity > 0), "
                          "unit_price REAL, "
                          "FOREIGN KEY(sale_id) REFERENCES sales(id) ON DELETE CASCADE, "
                          "FOREIGN KEY(product_id) REFERENCES products(id))");

    // ========================================================================
    // Table Fournisseurs
    // ========================================================================
    success &= query.exec("CREATE TABLE IF NOT EXISTS suppliers ("
                          "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                          "name TEXT NOT NULL UNIQUE, "
                          "contact TEXT, "
                          "phone TEXT, "
                          "email TEXT, "
                          "address TEXT)");

    // ========================================================================
    // Table Patients
    // ========================================================================
    success &= query.exec("CREATE TABLE IF NOT EXISTS patients ("
                          "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                          "first_name TEXT NOT NULL, "
                          "last_name TEXT NOT NULL, "
                          "phone TEXT, "
                          "email TEXT, "
                          "date_of_birth TEXT, "
                          "blood_type TEXT, "
                          "address TEXT, "
                          "notes TEXT)");

    // ========================================================================
    // Table Ordonnances
    // ========================================================================
    success &= query.exec("CREATE TABLE IF NOT EXISTS prescriptions ("
                          "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                          "patient_id INTEGER, "
                          "doctor_name TEXT, "
                          "date_created TEXT DEFAULT (date('now')), "
                          "status TEXT DEFAULT 'pending', "
                          "priority TEXT DEFAULT 'normal', "
                          "notes TEXT, "
                          "FOREIGN KEY(patient_id) REFERENCES patients(id))");

    // ========================================================================
    // Table Lignes d'ordonnances
    // ========================================================================
    success &= query.exec("CREATE TABLE IF NOT EXISTS prescription_items ("
                          "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                          "prescription_id INTEGER, "
                          "product_id INTEGER, "
                          "dosage TEXT, "
                          "duration TEXT, "
                          "quantity INTEGER, "
                          "FOREIGN KEY(prescription_id) REFERENCES prescriptions(id) ON DELETE CASCADE, "
                          "FOREIGN KEY(product_id) REFERENCES products(id))");

    // ========================================================================
    // Table Utilisateurs (si elle n'existe pas déjà)
    // ========================================================================
    success &= query.exec("CREATE TABLE IF NOT EXISTS users ("
                          "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                          "username TEXT NOT NULL UNIQUE, "
                          "password TEXT NOT NULL, "
                          "role TEXT DEFAULT 'caissier', "
                          "full_name TEXT)");

    if (!success) {
        lastError = query.lastError().text();
        qCritical() << "Table Creation Error:" << lastError;
        return false;
    }

    qDebug() << "[Database] ✅ Tables initialisées avec succès";
    return true;
}

QSqlDatabase Database::getConnection() {
    return db;
}

bool Database::executeQuery(const QString &sql) {
    QSqlQuery query(db);
    if (!query.exec(sql)) {
        lastError = query.lastError().text();
        qCritical() << "SQL Error:" << lastError << "| Query:" << sql;
        return false;
    }
    return true;
}

QString Database::getLastError() {
    return lastError;
}