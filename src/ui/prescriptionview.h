#ifndef PRESCRIPTIONVIEW_H
#define PRESCRIPTIONVIEW_H

#include <QWidget>
#include <QTableWidget>
#include <QListWidget>
#include <QPushButton>
#include <QComboBox>
#include "data/prescriptiondao.h"

class PrescriptionView : public QWidget {
    Q_OBJECT
public:
    explicit PrescriptionView(QWidget *parent = nullptr);
    void refreshData();

private slots:
    void onNewPrescription();
    void onStatusChanged(const QString &status);
    void onProcessPrescription();
    void onDeletePrescription();

private:
    void setupUI();
    void populateTable(const QVector<Prescription> &prescriptions);
    void populatePendingList(const QVector<Prescription> &prescriptions);
    int getSelectedId() const;

    QTableWidget *tableView;
    QListWidget *pendingList;
    QComboBox *statusFilter;
    QPushButton *btnNew, *btnProcess, *btnDelete;
};

#endif // PRESCRIPTIONVIEW_H