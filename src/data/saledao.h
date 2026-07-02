#ifndef SALEDAO_H
#define SALEDAO_H

#include <QVector>
#include <QString>
#include <QDate>  // ← Pour le champ saleDate

struct SaleItem {
    int productId = 0;
    QString productName;
    int quantity = 0;
    double unitPrice = 0.0;   // Prix HT
    double totalLine = 0.0;   // Total Ligne TTC
    QDate saleDate;           // ← NOUVEAU : Date de la vente (pour Dashboard/Reports)
};

class SaleDAO {
public:
    // Gestion des transactions (optionnel, pour atomicité)
    static bool startTransaction();
    static bool commitTransaction();
    static bool rollbackTransaction();

    // CRUD Ventes
    static bool addSale(const QVector<SaleItem> &items);
    static QVector<SaleItem> getRecentSales(int limit = 10);
};

#endif // SALEDAO_H