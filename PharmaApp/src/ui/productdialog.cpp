#include "productdialog.h"
#include "data/supplierdao.h" // ← NOUVEAU
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QDate>
#include <QDebug>
#include <QLabel>

ProductDialog::ProductDialog(ProductType type, bool isEdit, const Product &p, QWidget *parent)
    : QDialog(parent), m_forcedType(type), m_product(p), m_isEdit(isEdit) {
    setupUI();
    loadSuppliers(); // ← Charge les fournisseurs APRÈS création de l'UI
    setWindowTitle(isEdit ? "Modifier le produit" : "Ajouter un produit");

    if (isEdit) {
        editName->setText(p.name);
        editPrice->setText(QString::number(p.price, 'f', 2));
        editQuantity->setText(QString::number(p.quantity));
        editBarcode->setText(p.barcode);
        editExpiry->setDate(p.expiryDate.isEmpty() ? QDate::currentDate().addYears(1) : QDate::fromString(p.expiryDate, "yyyy-MM-dd"));

        // Sélectionne le fournisseur existant
        int supIdx = comboSupplier->findText(p.supplier);
        comboSupplier->setCurrentIndex(supIdx == -1 ? 0 : supIdx);

        int catIdx = comboCategory->findText(p.category);
        comboCategory->setCurrentIndex(catIdx == -1 ? 0 : catIdx);
        spinTVA->setValue(p.tvaRate);
    } else {
        editExpiry->setDate(QDate::currentDate().addYears(1));
        comboCategory->setCurrentIndex(0);
        spinTVA->setValue(type == TypeMedicine ? 0.10 : 0.20);
    }
}

void ProductDialog::setupUI() {
    auto *form = new QFormLayout;
    form->addRow("Nom du produit *", editName = new QLineEdit);
    editName->setPlaceholderText("Ex: Doliprane 1000mg / Crème Nivea");

    auto *priceLayout = new QHBoxLayout;
    editPrice = new QLineEdit; editPrice->setPlaceholderText("0.00");
    priceLayout->addWidget(editPrice); priceLayout->addWidget(new QLabel("€ (HT)"));
    form->addRow("Prix de vente", priceLayout);

    form->addRow("Quantité en stock", editQuantity = new QLineEdit);
    editQuantity->setPlaceholderText("0");

    form->addRow("Code-barres", editBarcode = new QLineEdit);
    form->addRow("Date d'expiration", editExpiry = new QDateEdit);
    editExpiry->setCalendarPopup(true);

    // === FOURNISSEUR (Menu déroulant + Éditable) ===
    comboSupplier = new QComboBox;
    comboSupplier->setEditable(true); // Permet de taper un nouveau fournisseur
    comboSupplier->setPlaceholderText("Sélectionner ou taper...");
    form->addRow("Fournisseur", comboSupplier);

    // === CATÉGORIES DYNAMIQUES ===
    comboCategory = new QComboBox;
    if (m_forcedType == TypeMedicine) {
        comboCategory->addItems({"Antibiotiques", "Antalgiques", "Anti-inflammatoires", "Vitamines/Compléments", "Antiseptiques", "Autres"});
    } else {
        comboCategory->addItems({"Hygiène & Beauté", "Bébé & Maman", "Compléments Alimentaires", "Matériel Médical", "Accessoires", "Autres"});
    }
    form->addRow(m_forcedType == TypeMedicine ? "Catégorie Médicament" : "Catégorie Market", comboCategory);

    spinTVA = new QDoubleSpinBox;
    spinTVA->setRange(0.0, 1.0); spinTVA->setSingleStep(0.01);
    spinTVA->setSuffix(" (TVA)");
    spinTVA->setValue(m_forcedType == TypeMedicine ? 0.10 : 0.20);
    form->addRow("Taux TVA", spinTVA);

    auto *btnLayout = new QHBoxLayout;
    btnSave = new QPushButton(m_isEdit ? "Modifier" : "Ajouter"); btnSave->setObjectName("primaryBtn");
    btnCancel = new QPushButton("Annuler");
    btnLayout->addStretch(); btnLayout->addWidget(btnSave); btnLayout->addWidget(btnCancel);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(form); mainLayout->addLayout(btnLayout);

    connect(btnSave, &QPushButton::clicked, this, [this]() { if(validateInputs()) accept(); });
    connect(btnCancel, &QPushButton::clicked, this, &QDialog::reject);
}

void ProductDialog::loadSuppliers() {
    comboSupplier->clear();
    comboSupplier->addItem("Sélectionner un fournisseur...");

    auto suppliers = SupplierDAO::getAll();
    for (const auto &s : suppliers) {
        comboSupplier->addItem(s.name);
    }
}

bool ProductDialog::validateInputs() {
    if (editName->text().trimmed().isEmpty()) { QMessageBox::warning(this, "Erreur", "Nom obligatoire."); return false; }
    if (editPrice->text().trimmed().isEmpty() || editPrice->text().toDouble() <= 0) { QMessageBox::warning(this, "Erreur", "Prix > 0 requis."); return false; }
    return true;
}

Product ProductDialog::getProduct() const {
    Product p = m_product;
    p.name = editName->text().trimmed();
    p.price = editPrice->text().toDouble();
    p.quantity = editQuantity->text().toInt();
    p.barcode = editBarcode->text().trimmed();
    p.expiryDate = editExpiry->date().toString("yyyy-MM-dd");

    // Prend le texte saisi ou sélectionné
    p.supplier = comboSupplier->currentText().trimmed();
    p.category = comboCategory->currentText();
    p.type = m_forcedType;
    p.tvaRate = spinTVA->value();
    return p;
}