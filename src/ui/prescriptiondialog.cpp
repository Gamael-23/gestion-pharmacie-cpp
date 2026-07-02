#include "prescriptiondialog.h"
#include "data/patientdao.h"
#include "data/productdao.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QLabel>
#include <QScrollArea>

PrescriptionDialog::PrescriptionDialog(QWidget *parent)
    : QDialog(parent) {
    setupUI();
    setWindowTitle("Nouvelle Ordonnance");
    setFixedSize(750, 600);
    loadPatients();
    loadProducts();
}

void PrescriptionDialog::setupUI() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(16);

    // === SECTION 1: INFO ORDONNANCE ===
    QWidget *infoPanel = new QWidget;
    infoPanel->setObjectName("panel");
    auto *formLayout = new QFormLayout(infoPanel);
    formLayout->setSpacing(12);

    comboPatient = new QComboBox; comboPatient->setPlaceholderText("Sélectionner un patient");
    editDoctor = new QLineEdit; editDoctor->setPlaceholderText("Dr. Dupont");
    comboPriority = new QComboBox; comboPriority->addItems({"Normal", "Urgent"});
    editNotes = new QTextEdit; editNotes->setFixedHeight(50); editNotes->setPlaceholderText("Remarques médicales, allergies...");

    formLayout->addRow("<b style='color:#fff;'>Patient</b>", comboPatient);
    formLayout->addRow("<b style='color:#fff;'>Médecin prescripteur</b>", editDoctor);
    formLayout->addRow("<b style='color:#fff;'>Priorité</b>", comboPriority);
    formLayout->addRow("<b style='color:#fff;'>Notes</b>", editNotes);
    mainLayout->addWidget(infoPanel);

    // === SECTION 2: AJOUT DE MÉDICAMENTS ===
    auto *medLayout = new QHBoxLayout;
    comboProduct = new QComboBox; comboProduct->setPlaceholderText("Rechercher un médicament..."); comboProduct->setEditable(true);
    editDosage = new QLineEdit; editDosage->setPlaceholderText("Ex: 1 cp matin et soir");
    editDuration = new QLineEdit; editDuration->setPlaceholderText("Ex: 7 jours");
    spinQty = new QSpinBox; spinQty->setRange(1, 99); spinQty->setValue(1);
    btnAdd = new QPushButton("➕ Ajouter"); btnAdd->setObjectName("secondary");

    medLayout->addWidget(comboProduct, 2);
    medLayout->addWidget(editDosage, 2);
    medLayout->addWidget(editDuration, 1);
    medLayout->addWidget(spinQty);
    medLayout->addWidget(btnAdd);
    mainLayout->addLayout(medLayout);

    // === SECTION 3: TABLEAU TRAITEMENT ===
    itemsTable = new QTableWidget(0, 4);
    itemsTable->setHorizontalHeaderLabels({"Médicament", "Posologie", "Durée", "Qté"});
    itemsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    itemsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    itemsTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    itemsTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    itemsTable->setShowGrid(false);
    itemsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    itemsTable->setFixedHeight(180);
    mainLayout->addWidget(itemsTable);

    btnRemove = new QPushButton("🗑️ Supprimer la ligne"); btnRemove->setObjectName("danger");
    auto *tableActions = new QHBoxLayout;
    tableActions->addStretch();
    tableActions->addWidget(btnRemove);
    mainLayout->addLayout(tableActions);

    // === SECTION 4: BOUTONS FINAUX ===
    auto *finalLayout = new QHBoxLayout;
    btnCancel = new QPushButton("Annuler"); btnCancel->setObjectName("secondary");
    btnSave = new QPushButton("💾 Enregistrer l'ordonnance"); btnSave->setObjectName("primaryBtn");
    finalLayout->addStretch();
    finalLayout->addWidget(btnCancel);
    finalLayout->addWidget(btnSave);
    mainLayout->addLayout(finalLayout);

    // Connexions
    connect(btnAdd, &QPushButton::clicked, this, &PrescriptionDialog::onAddItem);
    connect(btnRemove, &QPushButton::clicked, this, &PrescriptionDialog::onRemoveItem);
    connect(btnSave, &QPushButton::clicked, this, &PrescriptionDialog::onSave);
    connect(btnCancel, &QPushButton::clicked, this, &QDialog::reject);
}

void PrescriptionDialog::loadPatients() {
    comboPatient->clear();
    comboPatient->addItem("Sélectionner un patient...", 0);
    for (const auto &p : PatientDAO::getAll()) {
        comboPatient->addItem(QString("%1 %2").arg(p.firstName, p.lastName), p.id);
    }
}

void PrescriptionDialog::loadProducts() {
    comboProduct->clear();
    for (const auto &p : ProductDAO::getAll()) {
        // ✅ CORRECTION: Utilisation de p.type au lieu de p.category
        QString typeLabel = (p.type == TypeMarket) ? "Market" : "Médicament";
        comboProduct->addItem(QString("%1 [%2]").arg(p.name, typeLabel), p.id);
    }
}

void PrescriptionDialog::onAddItem() {
    int prodId = comboProduct->currentData().toInt();
    if (prodId == 0) {
        QMessageBox::warning(this, "Erreur", "Veuillez sélectionner un médicament.");
        return;
    }

    QString dosage = editDosage->text().trimmed();
    QString duration = editDuration->text().trimmed();
    int qty = spinQty->value();

    int row = itemsTable->rowCount();
    itemsTable->insertRow(row);
    itemsTable->setItem(row, 0, new QTableWidgetItem(comboProduct->currentText()));
    itemsTable->item(row, 0)->setData(Qt::UserRole, prodId); // Stocker l'ID
    itemsTable->setItem(row, 1, new QTableWidgetItem(dosage));
    itemsTable->setItem(row, 2, new QTableWidgetItem(duration));
    itemsTable->setItem(row, 3, new QTableWidgetItem(QString::number(qty)));

    // Reset champs
    editDosage->clear();
    editDuration->clear();
    spinQty->setValue(1);
}

void PrescriptionDialog::onRemoveItem() {
    int row = itemsTable->currentRow();
    if (row >= 0) itemsTable->removeRow(row);
}

QVector<PrescriptionItem> PrescriptionDialog::getItemsFromTable() const {
    QVector<PrescriptionItem> items;
    for (int i = 0; i < itemsTable->rowCount(); ++i) {
        PrescriptionItem item;
        item.productId = itemsTable->item(i, 0)->data(Qt::UserRole).toInt();
        item.productName = itemsTable->item(i, 0)->text();
        item.dosage = itemsTable->item(i, 1)->text();
        item.duration = itemsTable->item(i, 2)->text();
        item.quantity = itemsTable->item(i, 3)->text().toInt();
        items.append(item);
    }
    return items;
}

void PrescriptionDialog::onSave() {
    Prescription p;
    p.patientId = comboPatient->currentData().toInt();
    p.doctorName = editDoctor->text().trimmed();
    p.priority = comboPriority->currentText() == "Urgent" ? "urgent" : "normal";
    p.notes = editNotes->toPlainText().trimmed();
    p.status = "pending";
    p.items = getItemsFromTable();

    if (p.patientId == 0 || p.doctorName.isEmpty() || p.items.isEmpty()) {
        QMessageBox::warning(this, "Validation", "Veuillez sélectionner un patient, un médecin et ajouter au moins un médicament.");
        return;
    }

    if (PrescriptionDAO::add(p)) {
        QMessageBox::information(this, "Succès", "Ordonnance enregistrée avec succès !");
        accept();
    } else {
        QMessageBox::critical(this, "Erreur", "Impossible d'enregistrer l'ordonnance.\nVérifiez les données.");
    }
}