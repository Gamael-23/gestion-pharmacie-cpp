#include "saledao.h"
#include "database.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QDateTime>

bool SaleDAO::startTransaction() {
    return Database::getConnection().transaction();
}

bool SaleDAO::commitTransaction() {
    return Database::getConnection().commit();
}

bool SaleDAO::rollbackTransaction() {
    return Database::getConnection().rollback();
}

QVector<SaleItem> SaleDAO::getRecentSales(int limit) {
    QVector<SaleItem> list;
    QSqlQuery q(Database::getConnection());

    // ✅ CORRECTION 1: Calculer le total TTC (avec TVA) et récupérer sale_date
    // ✅ CORRECTION 2: LIMIT avec valeur directe (pas de bind) pour SQLite
    QString sql = "SELECT p.name, si.quantity, si.unit_price * (1 + COALESCE(p.tva_rate, 0.20)) as total_ttc, "
                  "date(s.sale_date) as sale_date_str "
                  "FROM sale_items si "
                  "JOIN products p ON si.product_id = p.id "
                  "JOIN sales s ON si.sale_id = s.id "
                  "ORDER BY s.sale_date DESC LIMIT " + QString::number(limit);

    if (q.exec(sql)) {
        while (q.next()) {
            SaleItem s;
            s.productName = q.value(0).toString();
            s.quantity = q.value(1).toInt();
            s.totalLine = q.value(2).toDouble();  // ← TTC, cohérent avec SaleView
            s.saleDate = QDate::fromString(q.value(3).toString(), "yyyy-MM-dd");
            list.append(s);
        }
    } else {
        qWarning() << "[SaleDAO] Erreur getRecentSales:" << q.lastError().text();
    }
    return list;
}

bool SaleDAO::addSale(const QVector<SaleItem> &items) {
    if (items.isEmpty()) return false;

    // === DÉBUT TRANSACTION ===
    if (!startTransaction()) {
        qCritical() << "[SaleDAO] Échec démarrage transaction";
        return false;
    }

    try {
        // 1. Insérer l'en-tête de la vente
        // ✅ CORRECTION 3: AJOUTER sale_date avec datetime('now') pour que Dashboard trouve la vente !
        QSqlQuery saleQuery(Database::getConnection());
        saleQuery.prepare("INSERT INTO sales (total, sale_date, payment_method) VALUES (:total, datetime('now'), :method)");

        double grandTotal = 0.0;
        for (const auto &item : items) {
            grandTotal += item.totalLine;  // totalLine est déjà TTC (calculé dans SaleView)
        }
        saleQuery.bindValue(":total", grandTotal);
        saleQuery.bindValue(":method", "Cash");

        if (!saleQuery.exec()) {
            qWarning() << "[SaleDAO] Erreur insert sale:" << saleQuery.lastError().text();
            rollbackTransaction();
            return false;
        }

        int saleId = saleQuery.lastInsertId().toInt();

        // 2. Insérer les lignes et DÉDUIRE le stock
        QSqlQuery itemQuery(Database::getConnection());
        itemQuery.prepare("INSERT INTO sale_items (sale_id, product_id, quantity, unit_price) "
                          "VALUES (:sid, :pid, :qty, :price)");

        QSqlQuery stockQuery(Database::getConnection());
        stockQuery.prepare("UPDATE products SET quantity = quantity - :qty WHERE id = :pid AND quantity >= :qty");

        for (const auto &item : items) {
            // Insertion ligne de vente
            itemQuery.bindValue(":sid", saleId);
            itemQuery.bindValue(":pid", item.productId);
            itemQuery.bindValue(":qty", item.quantity);
            itemQuery.bindValue(":price", item.unitPrice);  // Prix HT stocké

            if (!itemQuery.exec()) {
                qWarning() << "[SaleDAO] Erreur insert sale_item:" << itemQuery.lastError().text();
                rollbackTransaction();
                return false;
            }

            // Mise à jour stock (échoue si pas assez de stock)
            stockQuery.bindValue(":qty", item.quantity);
            stockQuery.bindValue(":pid", item.productId);

            if (!stockQuery.exec()) {
                qWarning() << "[SaleDAO] Erreur update stock (produit:" << item.productId << "):" << stockQuery.lastError().text();
                rollbackTransaction();
                return false;
            }

            // Vérifier que le stock a bien été déduit
            if (stockQuery.numRowsAffected() == 0) {
                qWarning() << "[SaleDAO] Stock insuffisant pour produit:" << item.productId;
                rollbackTransaction();
                return false;
            }
        }

        // === COMMIT SI TOUT EST OK ===
        if (!commitTransaction()) {
            qCritical() << "[SaleDAO] Échec commit transaction";
            rollbackTransaction();
            return false;
        }

        qInfo() << "[SaleDAO] ✅ Vente #" << saleId << " enregistrée (" << grandTotal << "€ TTC)";
        return true;

    } catch (...) {
        qCritical() << "[SaleDAO] Exception dans addSale";
        rollbackTransaction();
        return false;
    }
}