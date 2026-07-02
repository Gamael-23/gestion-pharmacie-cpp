#ifndef STOCKVIEW_H
#define STOCKVIEW_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QTableView>
#include <QStandardItemModel>
#include "data/productdao.h"

class StockView : public QWidget {
    Q_OBJECT
public:
    explicit StockView(ProductType filterType = TypeMedicine, QWidget *parent = nullptr);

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
    QStandardItemModel *model;

    ProductType m_filterType;
    QString m_title;
};

#endif // STOCKVIEW_H