#ifndef PATIENTVIEW_H
#define PATIENTVIEW_H

#include <QWidget>
#include <QTableView>
#include <QStandardItemModel>
#include <QLineEdit>
#include <QPushButton>
#include "data/patientdao.h"  // Assure-toi que ce fichier existe

class PatientView : public QWidget {
    Q_OBJECT
public:
    explicit PatientView(QWidget *parent = nullptr);
    void refreshTable();

private slots:
    void onAddClicked();
    void onEditClicked();
    void onDeleteClicked();
    void onSearchChanged(const QString &text);

private:
    void setupUI();
    void populateTable(const QVector<Patient> &patients);
    int getSelectedId() const;

    QTableView *tableView;
    QStandardItemModel *model;
    QLineEdit *searchBar;
    QPushButton *btnAdd, *btnEdit, *btnDelete;
};

#endif // PATIENTVIEW_H