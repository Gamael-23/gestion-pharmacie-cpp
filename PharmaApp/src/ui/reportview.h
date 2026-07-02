#ifndef REPORTVIEW_H
#define REPORTVIEW_H

#include <QWidget>
#include <QLabel>
#include <QTableWidget>
#include <QDateEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include "data/saledao.h"
#include "data/statdao.h"

class ReportView : public QWidget {
    Q_OBJECT
public:
    explicit ReportView(QWidget *parent = nullptr);

private slots:
    void onGenerateReport();
    void onExportCSV();

private:
    void setupUI();
    void updateStats();
    void updateSalesTable();

    // Filtres de date
    QDateEdit *dateStart;
    QDateEdit *dateEnd;
    QPushButton *btnGenerate;
    QPushButton *btnExport;

    // Statistiques (QWidget car ce sont des conteneurs)
    QWidget *lblTotalSales;
    QWidget *lblTotalRevenue;
    QWidget *lblAvgSale;

    // Tableau des ventes
    QTableWidget *tableSales;
};

#endif // REPORTVIEW_H