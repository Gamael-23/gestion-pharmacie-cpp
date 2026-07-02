#ifndef SUPPLIERVIEW_H
#define SUPPLIERVIEW_H

#include <QWidget>
#include <QTableView>
#include <QStandardItemModel>
#include <QLineEdit>
#include <QPushButton>
#include "data/supplierdao.h"

class SupplierView : public QWidget {
    Q_OBJECT
public:
    explicit SupplierView(QWidget *parent = nullptr);
    void refreshTable();

private slots:
    void onSearchChanged(const QString &text);
    void onAddClicked();
    void onEditClicked();
    void onDeleteClicked();

private:
    void setupUI();
    void populateTable(const QVector<Supplier> &suppliers);
    int getSelectedId() const;

    QTableView *tableView;
    QStandardItemModel *model;
    QLineEdit *searchBar;
    QPushButton *btnAdd, *btnEdit, *btnDelete;
};

#endif // SUPPLIERVIEW_H