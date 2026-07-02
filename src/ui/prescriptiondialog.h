#ifndef PRESCRIPTIONDIALOG_H
#define PRESCRIPTIONDIALOG_H

#include <QDialog>
#include <QComboBox>
#include <QLineEdit>
#include <QTextEdit>
#include <QTableWidget>
#include <QSpinBox>
#include <QPushButton>
#include "data/prescriptiondao.h"

class PrescriptionDialog : public QDialog {
    Q_OBJECT
public:
    explicit PrescriptionDialog(QWidget *parent = nullptr);

private slots:
    void onAddItem();
    void onRemoveItem();
    void onSave();

private:
    void setupUI();
    void loadPatients();
    void loadProducts();
    QVector<PrescriptionItem> getItemsFromTable() const;

    QComboBox *comboPatient, *comboProduct, *comboPriority;
    QLineEdit *editDoctor, *editDosage, *editDuration;
    QSpinBox *spinQty;
    QTextEdit *editNotes;
    QTableWidget *itemsTable;
    QPushButton *btnAdd, *btnRemove, *btnSave, *btnCancel;
};

#endif // PRESCRIPTIONDIALOG_H