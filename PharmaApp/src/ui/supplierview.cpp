#include "supplierview.h"
#include "supplierdialog.h"
#include "data/supplierdao.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QDebug>

// ← AJOUT CRITIQUE : Initialisation du modèle à 0 dans le constructeur
SupplierView::SupplierView(QWidget *parent) : QWidget(parent), model(nullptr) {
    setupUI();
    refreshTable();
}

void SupplierView::setupUI() {
    searchBar = new QLineEdit;
    searchBar->setPlaceholderText("🔍 Rechercher un fournisseur...");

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

    connect(searchBar, &QLineEdit::textChanged, this, &SupplierView::onSearchChanged);
    connect(btnAdd, &QPushButton::clicked, this, &SupplierView::onAddClicked);
    connect(btnEdit, &QPushButton::clicked, this, &SupplierView::onEditClicked);
    connect(btnDelete, &QPushButton::clicked, this, &SupplierView::onDeleteClicked);
}

void SupplierView::populateTable(const QVector<Supplier> &suppliers) {
    // ← CORRECTION: Vérifie si le modèle existe (grâce à l'init à nullptr)
    if (!model) {
        model = new QStandardItemModel(0, 5, this);
        model->setHorizontalHeaderLabels({"ID", "Nom", "Contact", "Téléphone", "Email"});
        tableView->setModel(model);
        tableView->hideColumn(0);
        tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    } else {
        model->removeRows(0, model->rowCount());
    }

    for (const auto &s : suppliers) {
        QList<QStandardItem*> row;
        row << new QStandardItem(QString::number(s.id))
            << new QStandardItem(s.name) << new QStandardItem(s.contact)
            << new QStandardItem(s.phone) << new QStandardItem(s.email);
        model->appendRow(row);
    }
}

void SupplierView::refreshTable() {
    auto suppliers = SupplierDAO::getAll();
    if (suppliers.isEmpty()) {
        qInfo() << "[SupplierView] Aucun fournisseur trouvé";
    }
    populateTable(suppliers);
}

void SupplierView::onSearchChanged(const QString &text) {
    auto all = SupplierDAO::getAll();
    QVector<Supplier> filtered;
    for (const auto &s : all) {
        if (s.name.contains(text, Qt::CaseInsensitive) || s.email.contains(text, Qt::CaseInsensitive))
            filtered.append(s);
    }
    populateTable(filtered);
}

int SupplierView::getSelectedId() const {
    auto idx = tableView->selectionModel()->selectedRows();
    return idx.isEmpty() ? -1 : model->item(idx.first().row(), 0)->text().toInt();
}

void SupplierView::onAddClicked() {
    SupplierDialog dlg(false);
    if (dlg.exec() == QDialog::Accepted) {
        if (SupplierDAO::add(dlg.getSupplier())) {
            refreshTable();
        } else {
            qWarning() << "[SupplierView] Échec de l'ajout du fournisseur";
            QMessageBox::critical(this, "Erreur", "Échec de l'ajout.");
        }
    }
}

void SupplierView::onEditClicked() {
    int id = getSelectedId();
    if (id == -1) {
        QMessageBox::warning(this, "Info", "Sélectionnez un fournisseur.");
        return;
    }
    SupplierDialog dlg(true, SupplierDAO::getById(id));
    if (dlg.exec() == QDialog::Accepted) {
        Supplier s = dlg.getSupplier(); s.id = id;
        if (SupplierDAO::update(s)) {
            refreshTable();
        } else {
            qWarning() << "[SupplierView] Échec modification";
            QMessageBox::critical(this, "Erreur", "Échec de la modification.");
        }
    }
}

void SupplierView::onDeleteClicked() {
    int id = getSelectedId();
    if (id == -1) {
        QMessageBox::warning(this, "Info", "Sélectionnez un fournisseur.");
        return;
    }
    if (QMessageBox::question(this, "Confirmation", "Supprimer ce fournisseur ?") == QMessageBox::Yes) {
        if (SupplierDAO::remove(id)) {
            refreshTable();
        } else {
            qWarning() << "[SupplierView] Échec suppression";
            QMessageBox::critical(this, "Erreur", "Échec de la suppression.");
        }
    }
}