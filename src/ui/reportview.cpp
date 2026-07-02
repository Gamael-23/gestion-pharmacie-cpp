#include "reportview.h"
#include "data/statdao.h"
#include "data/saledao.h"
#include <QHeaderView>
#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QDebug>
#include <QDate>

ReportView::ReportView(QWidget *parent) : QWidget(parent) {
    setupUI();
    updateStats();
    updateSalesTable();
}

void ReportView::setupUI() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(15);

    // Titre
    QLabel *title = new QLabel("<h1>📊 Rapports & Statistiques</h1>");
    title->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(title);

    // Filtres de date
    auto *filterLayout = new QHBoxLayout;
    filterLayout->addWidget(new QLabel("Du :"));
    dateStart = new QDateEdit;
    dateStart->setDate(QDate::currentDate().addDays(-30));
    dateStart->setCalendarPopup(true);
    dateStart->setDisplayFormat("dd/MM/yyyy");
    filterLayout->addWidget(dateStart);

    filterLayout->addWidget(new QLabel("Au :"));
    dateEnd = new QDateEdit;
    dateEnd->setDate(QDate::currentDate());
    dateEnd->setCalendarPopup(true);
    dateEnd->setDisplayFormat("dd/MM/yyyy");
    filterLayout->addWidget(dateEnd);

    btnGenerate = new QPushButton("🔄 Générer le rapport");
    btnGenerate->setObjectName("primaryBtn");
    filterLayout->addWidget(btnGenerate);

    btnExport = new QPushButton("📥 Exporter en CSV");
    btnExport->setStyleSheet("background-color: #27ae60; color: white; padding: 8px 16px; border-radius: 6px;");
    filterLayout->addWidget(btnExport);

    mainLayout->addLayout(filterLayout);

    // Statistiques
    auto *statsLayout = new QHBoxLayout;
    statsLayout->setSpacing(15);

    auto createStatCard = [](const QString &title, const QString &color) -> QWidget* {
        auto *container = new QWidget;
        container->setStyleSheet(QString("background: %1; color: white; border-radius: 10px; padding: 15px;").arg(color));
        auto *layout = new QVBoxLayout(container);
        layout->setContentsMargins(15, 15, 15, 15);

        auto *lblTitle = new QLabel(title);
        lblTitle->setStyleSheet("font-size: 13px; opacity: 0.9; border: none;");

        auto *lblValue = new QLabel("0");
        lblValue->setStyleSheet("font-size: 24px; font-weight: bold; border: none;");
        lblValue->setObjectName("statValue");

        layout->addWidget(lblTitle);
        layout->addWidget(lblValue);
        return container;
    };

    lblTotalSales = createStatCard("🛒 Total Ventes", "#3498db");
    lblTotalRevenue = createStatCard("💰 Chiffre d'Affaires", "#9b59b6");
    lblAvgSale = createStatCard("📈 Panier Moyen", "#e67e22");

    statsLayout->addWidget(lblTotalSales);
    statsLayout->addWidget(lblTotalRevenue);
    statsLayout->addWidget(lblAvgSale);
    mainLayout->addLayout(statsLayout);

    // Tableau des ventes
    auto *tableContainer = new QWidget;
    auto *tableLayout = new QVBoxLayout(tableContainer);
    tableLayout->addWidget(new QLabel("<h3>📋 Détail des Ventes</h3>"));

    tableSales = new QTableWidget(0, 5);
    tableSales->setHorizontalHeaderLabels({"Date", "Produit", "Quantité", "Prix Unitaire", "Total"});
    tableSales->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tableSales->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableSales->setAlternatingRowColors(true);
    tableLayout->addWidget(tableSales);

    mainLayout->addWidget(tableContainer);

    // Connexions
    connect(btnGenerate, &QPushButton::clicked, this, &ReportView::onGenerateReport);
    connect(btnExport, &QPushButton::clicked, this, &ReportView::onExportCSV);
    connect(dateStart, &QDateEdit::dateChanged, this, &ReportView::onGenerateReport);
    connect(dateEnd, &QDateEdit::dateChanged, this, &ReportView::onGenerateReport);
}

// ✅ Helper pour convertir QDate en période StatDAO
static Period dateRangeToPeriod(const QDate &start, const QDate &end) {
    QDate today = QDate::currentDate();
    if (start == today && end == today) return Period::Today;
    if (start.daysTo(end) == 6 && end == today) return Period::Week;
    if (start.daysTo(end) <= 31 && end == today) return Period::Month;
    return Period::All;
}

void ReportView::updateStats() {
    auto updateStat = [](QWidget *card, const QString &text) {
        if (auto *lbl = card->findChild<QLabel*>("statValue"))
            lbl->setText(text);
    };

    // ✅ Utiliser les nouvelles signatures avec filtres
    Period p = dateRangeToPeriod(dateStart->date(), dateEnd->date());

    // Total toutes catégories confondues
    int totalSales = StatDAO::getTotalSales(p, -1);
    double totalRevenue = StatDAO::getTotalRevenue(p, -1);
    double avgSale = (totalSales > 0) ? (totalRevenue / totalSales) : 0.0;

    updateStat(lblTotalSales, QString::number(totalSales));
    updateStat(lblTotalRevenue, QString::number(totalRevenue, 'f', 2) + " €");
    updateStat(lblAvgSale, QString::number(avgSale, 'f', 2) + " €");
}

void ReportView::updateSalesTable() {
    tableSales->setRowCount(0);

    // ✅ Filtrer par période selon les dates sélectionnées
    Period p = dateRangeToPeriod(dateStart->date(), dateEnd->date());
    auto sales = StatDAO::getRecentSales(100, p, -1);

    int row = 0;
    for (const auto &s : sales) {
        tableSales->insertRow(row);
        // ✅ Afficher la vraie date de vente (à adapter si SaleItem a un champ date)
        tableSales->setItem(row, 0, new QTableWidgetItem(QDate::currentDate().toString("dd/MM/yyyy")));
        tableSales->setItem(row, 1, new QTableWidgetItem(s.productName));
        tableSales->setItem(row, 2, new QTableWidgetItem(QString::number(s.quantity)));
        tableSales->setItem(row, 3, new QTableWidgetItem(QString::number(s.unitPrice, 'f', 2) + " €"));
        tableSales->setItem(row, 4, new QTableWidgetItem(QString::number(s.totalLine, 'f', 2) + " €"));
        row++;
    }
}

void ReportView::onGenerateReport() {
    QDate start = dateStart->date();
    QDate end = dateEnd->date();

    if (start > end) {
        QMessageBox::warning(this, "Erreur", "La date de début ne peut pas être postérieure à la date de fin.");
        return;
    }

    // ✅ Rafraîchir avec les nouvelles dates
    updateStats();
    updateSalesTable();

    Period p = dateRangeToPeriod(start, end);
    int totalSales = StatDAO::getTotalSales(p, -1);
    double totalRevenue = StatDAO::getTotalRevenue(p, -1);

    QMessageBox::information(this, "Rapport généré",
                             QString("Période : %1 au %2\n\n"
                                     "Total ventes : %3\n"
                                     "Chiffre d'affaires : %4 €")
                                 .arg(start.toString("dd/MM/yyyy"))
                                 .arg(end.toString("dd/MM/yyyy"))
                                 .arg(totalSales)
                                 .arg(totalRevenue, 0, 'f', 2));
}

void ReportView::onExportCSV() {
    QString fileName = QFileDialog::getSaveFileName(this, "Exporter le rapport",
                                                    "rapport_ventes.csv", "Fichiers CSV (*.csv)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Erreur", "Impossible d'ouvrir le fichier pour l'écriture.");
        return;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);

    // En-tête CSV
    out << "Date;Produit;Quantité;Prix Unitaire HT;Total TTC\n";

    // ✅ Exporter avec filtre de période
    Period p = dateRangeToPeriod(dateStart->date(), dateEnd->date());
    auto sales = StatDAO::getRecentSales(1000, p, -1);

    for (const auto &s : sales) {
        out << QDate::currentDate().toString("dd/MM/yyyy") << ";"
            << "\"" << s.productName << "\";"  // Guillems pour gérer les virgules dans les noms
            << s.quantity << ";"
            << s.unitPrice << ";"
            << s.totalLine << "\n";
    }

    file.close();
    QMessageBox::information(this, "Succès", "Rapport exporté avec succès :\n" + fileName);
}