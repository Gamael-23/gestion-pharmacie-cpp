#include "supplierdialog.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>

SupplierDialog::SupplierDialog(bool isEdit, const Supplier &s, QWidget *parent)
    : QDialog(parent), m_supplier(s), m_isEdit(isEdit) {
    setupUI();
    setWindowTitle(isEdit ? "Modifier Fournisseur" : "Ajouter Fournisseur");
    if (isEdit) {
        editName->setText(s.name); editContact->setText(s.contact);
        editPhone->setText(s.phone); editEmail->setText(s.email); editAddress->setText(s.address);
    }
}

void SupplierDialog::setupUI() {
    auto *form = new QFormLayout;
    form->addRow("Nom *", editName = new QLineEdit);
    form->addRow("Contact", editContact = new QLineEdit);
    form->addRow("Téléphone", editPhone = new QLineEdit);
    form->addRow("Email", editEmail = new QLineEdit);
    form->addRow("Adresse", editAddress = new QLineEdit);

    auto *btnLayout = new QHBoxLayout;
    btnSave = new QPushButton(m_isEdit ? "Modifier" : "Ajouter"); btnSave->setObjectName("primaryBtn");
    btnCancel = new QPushButton("Annuler");
    btnLayout->addStretch(); btnLayout->addWidget(btnSave); btnLayout->addWidget(btnCancel);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(form); mainLayout->addLayout(btnLayout);

    connect(btnSave, &QPushButton::clicked, this, &SupplierDialog::accept);
    connect(btnCancel, &QPushButton::clicked, this, &SupplierDialog::reject);
}

Supplier SupplierDialog::getSupplier() const {
    Supplier s = m_supplier;
    s.name = editName->text().trimmed();
    s.contact = editContact->text().trimmed();
    s.phone = editPhone->text().trimmed();
    s.email = editEmail->text().trimmed();
    s.address = editAddress->text().trimmed();
    return s;
}