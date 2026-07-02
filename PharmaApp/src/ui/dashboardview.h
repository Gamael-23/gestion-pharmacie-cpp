#ifndef DASHBOARDVIEW_H
#define DASHBOARDVIEW_H

#include <QWidget>
#include <QLabel>
#include <QTableWidget>
#include <QComboBox>
#include "data/statdao.h"
#include "data/saledao.h"  // ← Pour SaleItem dans getRecentSales()

class DashboardView : public QWidget {
    Q_OBJECT
public:
    explicit DashboardView(QWidget *parent = nullptr);
    void refreshData();

private slots:
    void onPeriodChanged(int index);  // ← Changement de période (Jour/Semaine/Mois)

private:
    void setupUI();
    void updateCards();
    void updateRecentSales();
    void updateAlerts();

    // Filtre période
    QComboBox *comboPeriod = nullptr;

    // Cartes statistiques (widgets conteneurs)
    QWidget *cardProducts = nullptr;
    QWidget *cardSales = nullptr;
    QWidget *cardRevenue = nullptr;
    QWidget *cardPrescriptions = nullptr;

    // Tableaux
    QTableWidget *tableRecentSales = nullptr;
    QTableWidget *tableAlerts = nullptr;
};

#endif // DASHBOARDVIEW_H