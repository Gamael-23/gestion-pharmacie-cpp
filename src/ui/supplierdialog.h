#ifndef SUPPLIERDIALOG_H
#define SUPPLIERDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include "data/supplierdao.h"

class SupplierDialog : public QDialog {
    Q_OBJECT
public:
    explicit SupplierDialog(bool isEdit, const Supplier &s = {}, QWidget *parent = nullptr);
    Supplier getSupplier() const;

private:
    void setupUI();
    QLineEdit *editName, *editContact, *editPhone, *editEmail, *editAddress;
    QPushButton *btnSave, *btnCancel;
    Supplier m_supplier;
    bool m_isEdit;
};

#endif // SUPPLIERDIALOG_H