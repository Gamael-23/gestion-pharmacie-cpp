#include "dashboardview.h"
#include "data/prescriptiondao.h"
#include "data/statdao.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QDebug>
#include <QColor>

DashboardView::DashboardView(QWidget *parent) : QWidget(parent) {
    setupUI();
    refreshData();
}

void DashboardView::setupUI() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(20);

    // Header avec filtre période
    auto *headerLayout = new QHBoxLayout;
    headerLayout->addWidget(new QLabel("<h1>📊 Tableau de Bord</h1>"));
    headerLayout->addStretch();

    comboPeriod = new QComboBox;
    comboPeriod->addItems({"📅 Aujourd'hui", "📅 Cette Semaine", "📅 Ce Mois", "📅 Tout"});
    comboPeriod->setFixedWidth(160);
    comboPeriod->setStyleSheet("padding: 5px; border-radius: 6px;");
    headerLayout->addWidget(comboPeriod);
    mainLayout->addLayout(headerLayout);

    // Lambda pour créer une carte stylisée
    auto createCard = [](const QString &titleText, const QString &color) -> QWidget* {
        auto *c = new QWidget;
        c->setStyleSheet(QString("background: %1; color: white; border-radius: 12px; padding: 15px;").arg(color));
        auto *l = new QVBoxLayout(c);
        l->setContentsMargins(15, 15, 15, 15);

        auto *title = new QLabel(titleText);
        title->setStyleSheet("font-size: 14px; opacity: 0.9;");

        auto *value = new QLabel("0");
        value->setObjectName("cardValue");
        value->setStyleSheet("font-size: 24px; font-weight: bold;");

        l->addWidget(title);
        l->addWidget(value);
        return c;
    };

    cardProducts = createCard("📦 Total Produits", "#3498db");
    cardSales = createCard("🛒 Tickets", "#2ecc71");
    cardRevenue = createCard("💰 Chiffre d'Affaires", "#9b59b6");
    cardPrescriptions = createCard("📝 Ordonnances (En attente)", "#e67e22");

    auto *cardsLayout = new QHBoxLayout;
    cardsLayout->addWidget(cardProducts);
    cardsLayout->addWidget(cardSales);
    cardsLayout->addWidget(cardRevenue);
    cardsLayout->addWidget(cardPrescriptions);
    mainLayout->addLayout(cardsLayout);

    // Tableaux
    auto *tablesLayout = new QHBoxLayout;
    tablesLayout->setSpacing(20);

    // Tableau : Dernières Ventes
    auto *salesCont = new QWidget;
    auto *salesL = new QVBoxLayout(salesCont);
    salesL->addWidget(new QLabel("<h3>🛒 Dernières Ventes</h3>"));

    tableRecentSales = new QTableWidget(0, 3);
    tableRecentSales->setHorizontalHeaderLabels({"Produit", "Qté", "Total TTC"});
    tableRecentSales->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tableRecentSales->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableRecentSales->setAlternatingRowColors(true);
    salesL->addWidget(tableRecentSales);
    tablesLayout->addWidget(salesCont, 1);

    // Tableau : Alertes
    auto *alertsCont = new QWidget;
    auto *alertsL = new QVBoxLayout(alertsCont);
    alertsL->addWidget(new QLabel("<h3>⚠️ Alertes Stock & Expiration</h3>"));

    tableAlerts = new QTableWidget(0, 3);
    tableAlerts->setHorizontalHeaderLabels({"Produit", "Info", "Type"});
    tableAlerts->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tableAlerts->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableAlerts->setAlternatingRowColors(true);
    alertsL->addWidget(tableAlerts);
    tablesLayout->addWidget(alertsCont, 1);

    mainLayout->addLayout(tablesLayout);
    mainLayout->addStretch();

    connect(comboPeriod, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &DashboardView::onPeriodChanged);
}

void DashboardView::onPeriodChanged(int) {
    updateCards();
    updateRecentSales();
}

void DashboardView::updateCards() {
    auto updateLabel = [](QWidget *card, const QString &text) {
        if (auto *lbl = card->findChild<QLabel*>("cardValue"))
            lbl->setText(text);
    };

    Period p = static_cast<Period>(comboPeriod->currentIndex());

    updateLabel(cardProducts, QString::number(StatDAO::getTotalProducts()));

    // ✅ Séparation Pharma / Market avec formatage CORRECT
    int pharmaSales = StatDAO::getTotalSales(p, 0);
    int marketSales = StatDAO::getTotalSales(p, 1);
    updateLabel(cardSales, QString("💊 %1 | 🛍️ %2").arg(pharmaSales).arg(marketSales));

    double pharmaRev = StatDAO::getTotalRevenue(p, 0);
    double marketRev = StatDAO::getTotalRevenue(p, 1);
    // ✅ CORRECTION : %1 et %2 au lieu de %.2f (qui cause "Argument missing")
    updateLabel(cardRevenue, QString("💊 %1€ | 🛍️ %2€")
                                 .arg(pharmaRev, 0, 'f', 2)
                                 .arg(marketRev, 0, 'f', 2));

    // Ordonnances en attente
    int pending = 0;
    try { pending = PrescriptionDAO::getPendingCount(); }
    catch(...) { qWarning() << "[Dashboard] Erreur getPendingCount"; }
    updateLabel(cardPrescriptions, QString::number(pending));
}

void DashboardView::updateRecentSales() {
    tableRecentSales->setRowCount(0);
    Period p = static_cast<Period>(comboPeriod->currentIndex());

    // ✅ CORRECTION : Ajouter le 3ème paramètre typeFilter = -1 (tous)
    auto sales = StatDAO::getRecentSales(10, p, -1);

    int row = 0;
    for (const auto &s : sales) {
        tableRecentSales->insertRow(row);
        tableRecentSales->setItem(row, 0, new QTableWidgetItem(s.productName));
        tableRecentSales->setItem(row, 1, new QTableWidgetItem(QString::number(s.quantity)));
        tableRecentSales->setItem(row, 2, new QTableWidgetItem(QString::number(s.totalLine, 'f', 2) + " €"));
        row++;
    }
}

void DashboardView::updateAlerts() {
    tableAlerts->setRowCount(0);
    int row = 0;

    // 1️⃣ Alertes stock faible
    for (const auto &p : StatDAO::getLowStockProducts()) {
        tableAlerts->insertRow(row);
        tableAlerts->setItem(row, 0, new QTableWidgetItem(p.name));
        tableAlerts->setItem(row, 1, new QTableWidgetItem(QString::number(p.quantity)));

        auto *typeItem = new QTableWidgetItem("🔴 Stock Faible");
        typeItem->setForeground(QColor("#e74c3c"));
        tableAlerts->setItem(row, 2, typeItem);
        row++;
    }

    // 2️⃣ Alertes expiration
    for (const auto &p : StatDAO::getExpiringProducts()) {
        // Éviter les doublons
        bool exists = false;
        for (int i = 0; i < row; i++) {
            if (tableAlerts->item(i, 0) && tableAlerts->item(i, 0)->text() == p.name) {
                exists = true;
                break;
            }
        }
        if (!exists) {
            tableAlerts->insertRow(row);
            tableAlerts->setItem(row, 0, new QTableWidgetItem(p.name));
            tableAlerts->setItem(row, 1, new QTableWidgetItem(p.expiryDate));
            auto *typeItem = new QTableWidgetItem("📅 Expiration");
            typeItem->setForeground(QColor("#f39c12"));
            tableAlerts->setItem(row, 2, typeItem);
            row++;
        }
    }

    // Message si aucune alerte
    if (row == 0) {
        tableAlerts->insertRow(0);
        auto *msg = new QTableWidgetItem("✅ Aucune alerte pour le moment");
        msg->setTextAlignment(Qt::AlignCenter);
        msg->setForeground(QColor("#27ae60"));
        tableAlerts->setItem(0, 0, msg);
        tableAlerts->setSpan(0, 0, 1, 3);
    }
}

void DashboardView::refreshData() {
    updateCards();
    updateRecentSales();
    updateAlerts();
}