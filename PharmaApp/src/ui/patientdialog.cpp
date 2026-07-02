#include "patientdialog.h"
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMessageBox>
#include <QDate>
#include <QDebug>

PatientDialog::PatientDialog(bool isEdit, const Patient &p, QWidget *parent)
    : QDialog(parent), m_patient(p), m_isEdit(isEdit) {
    setupUI();
    setWindowTitle(isEdit ? "Modifier le patient" : "Ajouter un patient");

    if (isEdit) {
        editFirstName->setText(p.firstName);
        editLastName->setText(p.lastName);
        editPhone->setText(p.phone);
        editEmail->setText(p.email);
        editDob->setDate(p.dateOfBirth.isValid() ? p.dateOfBirth : QDate::currentDate().addYears(-30));
        comboBloodType->setCurrentText(p.bloodType);
        editAddress->setText(p.address);
        editNotes->setPlainText(p.notes);
    } else {
        // Valeur par défaut pour un nouveau patient (~30 ans)
        editDob->setDate(QDate::currentDate().addYears(-30));
    }
}

void PatientDialog::setupUI() {
    auto *form = new QFormLayout;
    form->addRow("Prénom *", editFirstName = new QLineEdit);
    form->addRow("Nom *", editLastName = new QLineEdit);
    form->addRow("Téléphone", editPhone = new QLineEdit);
    form->addRow("Email", editEmail = new QLineEdit);

    form->addRow("Date de naissance", editDob = new QDateEdit);
    editDob->setCalendarPopup(true);
    editDob->setDate(QDate::currentDate());

    comboBloodType = new QComboBox;
    comboBloodType->addItems({"", "A+", "A-", "B+", "B-", "AB+", "AB-", "O+", "O-"});
    form->addRow("Groupe sanguin", comboBloodType);

    form->addRow("Adresse", editAddress = new QLineEdit);
    form->addRow("Notes", editNotes = new QTextEdit);
    editNotes->setMaximumHeight(80);

    auto *btnLayout = new QHBoxLayout;
    btnSave = new QPushButton(m_isEdit ? "Modifier" : "Ajouter");
    btnSave->setObjectName("primaryBtn");
    btnCancel = new QPushButton("Annuler");
    btnLayout->addStretch();
    btnLayout->addWidget(btnSave);
    btnLayout->addWidget(btnCancel);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(form);
    mainLayout->addLayout(btnLayout);

    // ← CORRECTION: Validation avant acceptation
    connect(btnSave, &QPushButton::clicked, this, [this]() {
        if (validateInputs()) {
            accept();
        }
    });
    connect(btnCancel, &QPushButton::clicked, this, &QDialog::reject);
}

bool PatientDialog::validateInputs() {
    if (editFirstName->text().trimmed().isEmpty() || editLastName->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Erreur", "Le nom et le prénom sont obligatoires.");
        return false;
    }
    return true;
}

Patient PatientDialog::getPatient() const {
    Patient p = m_patient;
    p.firstName = editFirstName->text().trimmed();
    p.lastName = editLastName->text().trimmed();
    p.phone = editPhone->text().trimmed();
    p.email = editEmail->text().trimmed();
    p.dateOfBirth = editDob->date();
    p.bloodType = comboBloodType->currentText();
    p.address = editAddress->text().trimmed();
    p.notes = editNotes->toPlainText().trimmed();
    return p;
}