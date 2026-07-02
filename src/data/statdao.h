#ifndef STATDAO_H
#define STATDAO_H

#include <QString>
#include <QVector>
#include <QDate>
#include "productdao.h"
#include "saledao.h"  // ← Pour QVector<SaleItem>

// Périodes de filtrage pour les statistiques
enum class Period {
    Today,   // Aujourd'hui
    Week,    // 7 derniers jours
    Month,   // 30 derniers jours
    All      // Historique complet
};

class StatDAO {
public:
    // 📦 Produits
    static int getTotalProducts();

    // 🛒 Ventes (avec filtres période + type)
    // typeFilter: -1=Tous, 0=Pharma, 1=Market
    static int getTotalSales(Period p, int typeFilter = -1);
    static double getTotalRevenue(Period p, int typeFilter = -1);

    // ⚠️ Alertes
    static QVector<Product> getLowStockProducts();      // Stock <= 5
    static QVector<Product> getExpiringProducts();      // Expiration < 30 jours

    // 📋 Historique récent (pour le dashboard)
    static QVector<SaleItem> getRecentSales(int limit, Period p, int typeFilter = -1);
};

#endif // STATDAO_H