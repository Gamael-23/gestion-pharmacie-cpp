#ifndef STOCKMEDICINEVIEW_H
#define STOCKMEDICINEVIEW_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QTableView>
#include <QStandardItemModel>
#include "data/productdao.h"

class StockMedicineView : public QWidget {
    Q_OBJECT
public:
    explicit StockMedicineView(QWidget *parent = nullptr);

private slots:
    void onSearchChanged(const QString &text);
    void onAddClicked();
    void onEditClicked();
    void onDeleteClicked();

private:
    void setupUI();
    void populateTable(const QVector<Product> &products);
    void refreshTable();
    int getSelectedId() const;

    QLineEdit *searchBar;
    QPushButton *btnAdd, *btnEdit, *btnDelete;
    QTableView *tableView;
    QStandardItemModel *model = nullptr;
};

#endif // STOCKMEDICINEVIEW_H