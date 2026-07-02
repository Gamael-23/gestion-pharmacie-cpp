#include "statdao.h"
#include "database.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

// Helper : condition de date selon la période
static QString dateCondition(Period p) {
    switch (p) {
    case Period::Today: return "date(s.sale_date) = date('now')";
    case Period::Week:  return "date(s.sale_date) >= date('now', '-7 days')";
    case Period::Month: return "date(s.sale_date) >= date('now', '-1 month')";
    default:            return "1=1";
    }
}

// Helper : condition de type (Pharma/Market) - injection-safe car valeur contrôlée
static QString typeCondition(int typeFilter) {
    if (typeFilter == -1) return "";
    return "AND p.type = " + QString::number(typeFilter);
}

int StatDAO::getTotalProducts() {
    QSqlQuery q(Database::getConnection());
    if (q.exec("SELECT COUNT(*) FROM products") && q.next()) {
        return q.value(0).toInt();
    }
    qWarning() << "[StatDAO] Erreur getTotalProducts:" << q.lastError().text();
    return 0;
}

int StatDAO::getTotalSales(Period p, int typeFilter) {
    QSqlQuery q(Database::getConnection());
    QString sql = "SELECT COUNT(*) FROM sales s "
                  "JOIN sale_items si ON s.id = si.sale_id "
                  "JOIN products p ON si.product_id = p.id WHERE "
                  + dateCondition(p) + " " + typeCondition(typeFilter);

    if (q.exec(sql) && q.next()) {
        return q.value(0).toInt();
    }
    qWarning() << "[StatDAO] Erreur getTotalSales:" << q.lastError().text();
    return 0;
}

double StatDAO::getTotalRevenue(Period p, int typeFilter) {
    QSqlQuery q(Database::getConnection());
    QString sql = "SELECT COALESCE(SUM(s.total), 0) FROM sales s "
                  "JOIN sale_items si ON s.id = si.sale_id "
                  "JOIN products p ON si.product_id = p.id WHERE "
                  + dateCondition(p) + " " + typeCondition(typeFilter);

    if (q.exec(sql) && q.next()) {
        return q.value(0).toDouble();
    }
    qWarning() << "[StatDAO] Erreur getTotalRevenue:" << q.lastError().text();
    return 0.0;
}

QVector<Product> StatDAO::getLowStockProducts() {
    QVector<Product> list;
    QSqlQuery q(Database::getConnection());

    if (q.exec("SELECT * FROM products WHERE quantity <= 5 ORDER BY quantity ASC")) {
        while (q.next()) {
            Product p;
            p.id = q.value("id").toInt();
            p.name = q.value("name").toString();
            p.quantity = q.value("quantity").toInt();
            p.expiryDate = q.value("expiry_date").toString();
            p.type = static_cast<ProductType>(q.value("type").toInt());
            list.append(p);
        }
    } else {
        qWarning() << "[StatDAO] Erreur getLowStockProducts:" << q.lastError().text();
    }
    return list;
}

QVector<Product> StatDAO::getExpiringProducts() {
    QVector<Product> list;
    QSqlQuery q(Database::getConnection());

    QString sql = "SELECT * FROM products "
                  "WHERE expiry_date IS NOT NULL AND expiry_date != '' "
                  "AND date(expiry_date) <= date('now', '+30 days') "
                  "ORDER BY expiry_date ASC";

    if (q.exec(sql)) {
        while (q.next()) {
            Product p;
            p.id = q.value("id").toInt();
            p.name = q.value("name").toString();
            p.expiryDate = q.value("expiry_date").toString();
            p.type = static_cast<ProductType>(q.value("type").toInt());
            list.append(p);
        }
    } else {
        qWarning() << "[StatDAO] Erreur getExpiringProducts:" << q.lastError().text();
    }
    return list;
}

QVector<SaleItem> StatDAO::getRecentSales(int limit, Period p, int typeFilter) {
    QVector<SaleItem> list;
    QSqlQuery q(Database::getConnection());

    // ✅ CORRECTION : LIMIT avec valeur directe (pas de bind) pour éviter "Parameter count mismatch"
    // Le limit est un entier contrôlé en interne → pas de risque d'injection SQL
    QString sql = "SELECT p.name, si.quantity, si.unit_price * (1 + p.tva_rate) as total_ttc "
                  "FROM sale_items si "
                  "JOIN products p ON si.product_id = p.id "
                  "JOIN sales s ON si.sale_id = s.id WHERE "
                  + dateCondition(p) + " " + typeCondition(typeFilter) +
                  " ORDER BY s.sale_date DESC LIMIT " + QString::number(limit);

    // ✅ Pas de prepare/bind, juste exec() direct
    if (q.exec(sql)) {
        while (q.next()) {
            SaleItem s;
            s.productName = q.value(0).toString();
            s.quantity = q.value(1).toInt();
            s.totalLine = q.value(2).toDouble();
            list.append(s);
        }
    } else {
        qWarning() << "[StatDAO] Erreur getRecentSales:" << q.lastError().text();
    }
    return list;
}