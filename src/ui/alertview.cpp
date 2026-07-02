#include "alertview.h"
#include "data/statdao.h"
#include <QVBoxLayout>
#include <QHeaderView>
#include <QLabel>

AlertView::AlertView(QWidget *parent) : QWidget(parent) {
    setupUI();
    refreshData();
}

void AlertView::setupUI() {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(15);

    // Titre
    QLabel *title = new QLabel("<h2>⚠️ Alertes Stock & Expirations</h2>");
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    // Tableau des alertes
    tableAlerts = new QTableWidget(0, 4);
    tableAlerts->setHorizontalHeaderLabels({"Produit", "Qté Actuelle", "Date d'Expiration", "Type d'Alerte"});
    tableAlerts->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    tableAlerts->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    tableAlerts->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    tableAlerts->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    tableAlerts->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableAlerts->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableAlerts->setAlternatingRowColors(true);
    layout->addWidget(tableAlerts);
}

void AlertView::refreshData() {
    tableAlerts->setRowCount(0);
    int row = 0;

    // 1. Alertes Rupture de stock (quantité <= 5)
    auto lowStock = StatDAO::getLowStockProducts();
    for (const auto &p : lowStock) {
        tableAlerts->insertRow(row);

        QTableWidgetItem *nameItem = new QTableWidgetItem(p.name);
        nameItem->setForeground(QColor("#e74c3c")); // Rouge pour alerte critique
        tableAlerts->setItem(row, 0, nameItem);

        tableAlerts->setItem(row, 1, new QTableWidgetItem(QString::number(p.quantity)));
        tableAlerts->setItem(row, 2, new QTableWidgetItem(p.expiryDate.isEmpty() ? "N/A" : p.expiryDate));

        QTableWidgetItem *statusItem = new QTableWidgetItem("🔴 Stock faible");
        statusItem->setForeground(QColor("#e74c3c"));
        tableAlerts->setItem(row, 3, statusItem);

        row++;
    }

    // 2. Alertes Expirations proches (30 jours)
    auto expiring = StatDAO::getExpiringProducts();
    for (const auto &p : expiring) {
        // Éviter les doublons si le produit est déjà dans lowStock
        bool exists = false;
        for(int i = 0; i < row; i++) {
            if(tableAlerts->item(i, 0)->text() == p.name) {
                exists = true;
                break;
            }
        }

        if(!exists) {
            tableAlerts->insertRow(row);

            QTableWidgetItem *nameItem = new QTableWidgetItem(p.name);
            nameItem->setForeground(QColor("#f39c12")); // Orange pour expiration
            tableAlerts->setItem(row, 0, nameItem);

            tableAlerts->setItem(row, 1, new QTableWidgetItem(QString::number(p.quantity)));
            tableAlerts->setItem(row, 2, new QTableWidgetItem(p.expiryDate));

            QTableWidgetItem *statusItem = new QTableWidgetItem("📅 Expiration proche");
            statusItem->setForeground(QColor("#f39c12"));
            tableAlerts->setItem(row, 3, statusItem);

            row++;
        }
    }

    // Message si aucune alerte
    if(row == 0) {
        tableAlerts->insertRow(0);
        QTableWidgetItem *msgItem = new QTableWidgetItem("✅ Tout va bien ! Aucune alerte.");
        msgItem->setTextAlignment(Qt::AlignCenter);
        msgItem->setForeground(QColor("#27ae60"));
        tableAlerts->setItem(0, 0, msgItem);
        tableAlerts->setSpan(0, 0, 1, 4); // Fusionner les colonnes
    }
}