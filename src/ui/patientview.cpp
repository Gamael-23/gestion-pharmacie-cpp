#include "patientview.h"
#include "patientdialog.h"  // ← AJOUTÉ : Pour le formulaire
#include "data/patientdao.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QDebug>

// Initialisation critique à nullptr
PatientView::PatientView(QWidget *parent) : QWidget(parent), model(nullptr) {
    setupUI();
    refreshTable();
}

void PatientView::setupUI() {
    searchBar = new QLineEdit;
    searchBar->setPlaceholderText(" Rechercher un patient (nom, téléphone, email)...");

    btnAdd = new QPushButton("➕ Ajouter");
    btnEdit = new QPushButton("✏️ Modifier");
    btnDelete = new QPushButton("🗑️ Supprimer");

    auto *btnLayout = new QHBoxLayout;
    btnLayout->addWidget(btnAdd); btnLayout->addWidget(btnEdit); btnLayout->addWidget(btnDelete);

    tableView = new QTableView;
    tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableView->setSortingEnabled(true);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(searchBar);
    mainLayout->addLayout(btnLayout);
    mainLayout->addWidget(tableView);

    connect(searchBar, &QLineEdit::textChanged, this, &PatientView::onSearchChanged);
    connect(btnAdd, &QPushButton::clicked, this, &PatientView::onAddClicked);
    connect(btnEdit, &QPushButton::clicked, this, &PatientView::onEditClicked);
    connect(btnDelete, &QPushButton::clicked, this, &PatientView::onDeleteClicked);
}

void PatientView::populateTable(const QVector<Patient> &patients) {
    if (!model) {
        model = new QStandardItemModel(0, 5, this);
        model->setHorizontalHeaderLabels({"ID", "Nom & Prénom", "Téléphone", "Email", "Groupe Sanguin"});
        tableView->setModel(model);
        tableView->hideColumn(0);
        tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    } else {
        model->removeRows(0, model->rowCount());
    }

    for (const auto &p : patients) {
        QList<QStandardItem*> row;
        row << new QStandardItem(QString::number(p.id))
            << new QStandardItem(p.firstName + " " + p.lastName)
            << new QStandardItem(p.phone)
            << new QStandardItem(p.email)
            << new QStandardItem(p.bloodType);
        model->appendRow(row);
    }
}

void PatientView::refreshTable() {
    auto patients = PatientDAO::getAll();
    populateTable(patients);
}

void PatientView::onSearchChanged(const QString &text) {
    // Filtre côté client
    auto all = PatientDAO::getAll();
    QVector<Patient> filtered;
    for (const auto &p : all) {
        QString fullName = (p.firstName + " " + p.lastName).toLower();
        if (fullName.contains(text.toLower()) ||
            p.phone.contains(text) ||
            p.email.toLower().contains(text.toLower())) {
            filtered.append(p);
        }
    }
    populateTable(filtered);
}

int PatientView::getSelectedId() const {
    auto idx = tableView->selectionModel()->selectedRows();
    return idx.isEmpty() ? -1 : model->item(idx.first().row(), 0)->text().toInt();
}

void PatientView::onAddClicked() {
    // ✅ MODIFIÉ : Ouvre le formulaire et enregistre
    PatientDialog dlg(false); // false = mode Ajout
    if (dlg.exec() == QDialog::Accepted) {
        Patient p = dlg.getPatient();
        if (PatientDAO::add(p)) {
            qInfo() << "[PatientView] Patient ajouté avec succès";
            refreshTable();
        } else {
            qWarning() << "[PatientView] Erreur ajout patient";
            QMessageBox::critical(this, "Erreur", "Impossible d'ajouter le patient.");
        }
    }
}

void PatientView::onEditClicked() {
    int id = getSelectedId();
    if (id == -1) {
        QMessageBox::warning(this, "Info", "Sélectionnez un patient à modifier.");
        return;
    }

    // ✅ MODIFIÉ : Charge les données existantes et ouvre le formulaire
    Patient currentPatient = PatientDAO::getById(id);
    PatientDialog dlg(true, currentPatient); // true = mode Édition

    if (dlg.exec() == QDialog::Accepted) {
        Patient p = dlg.getPatient();
        p.id = id; // Garde le même ID
        if (PatientDAO::update(p)) {
            qInfo() << "[PatientView] Patient modifié avec succès";
            refreshTable();
        } else {
            qWarning() << "[PatientView] Erreur modification patient";
            QMessageBox::critical(this, "Erreur", "Impossible de modifier le patient.");
        }
    }
}

void PatientView::onDeleteClicked() {
    int id = getSelectedId();
    if (id == -1) {
        QMessageBox::warning(this, "Info", "Sélectionnez un patient à supprimer.");
        return;
    }
    if (QMessageBox::question(this, "Confirmation", "Supprimer ce patient ?") == QMessageBox::Yes) {
        if (PatientDAO::remove(id)) {
            qInfo() << "[PatientView] Patient supprimé";
            refreshTable();
        } else {
            QMessageBox::critical(this, "Erreur", "Impossible de supprimer le patient.");
        }
    }
}