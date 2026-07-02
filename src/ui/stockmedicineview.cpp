#include "stockmedicineview.h"
#include "productdialog.h"
#include "data/productdao.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QLabel>

StockMedicineView::StockMedicineView(QWidget *parent) : QWidget(parent) {
    setupUI();
    refreshTable();
}

void StockMedicineView::setupUI() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(16);

    mainLayout->addWidget(new QLabel("<h1>💊 Stock Pharmacie (Médicaments)</h1>"));

    searchBar = new QLineEdit;
    searchBar->setPlaceholderText(" Rechercher un médicament...");
    mainLayout->addWidget(searchBar);

    auto *btnLayout = new QHBoxLayout;
    btnAdd = new QPushButton("➕ Ajouter");
    btnEdit = new QPushButton("✏️ Modifier");
    btnDelete = new QPushButton("🗑️ Supprimer");
    btnLayout->addWidget(btnAdd);
    btnLayout->addWidget(btnEdit);
    btnLayout->addWidget(btnDelete);
    mainLayout->addLayout(btnLayout);

    tableView = new QTableView;
    tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableView->setSortingEnabled(true);
    mainLayout->addWidget(tableView);

    connect(searchBar, &QLineEdit::textChanged, this, &StockMedicineView::onSearchChanged);
    connect(btnAdd, &QPushButton::clicked, this, &StockMedicineView::onAddClicked);
    connect(btnEdit, &QPushButton::clicked, this, &StockMedicineView::onEditClicked);
    connect(btnDelete, &QPushButton::clicked, this, &StockMedicineView::onDeleteClicked);
}

void StockMedicineView::populateTable(const QVector<Product> &products) {
    if (!model) {
        model = new QStandardItemModel(0, 5, this);
        model->setHorizontalHeaderLabels({"ID", "Nom", "Prix HT", "Stock", "Expiration"});
        tableView->setModel(model);
        tableView->hideColumn(0);
        tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    } else {
        model->removeRows(0, model->rowCount());
    }

    for (const auto &p : products) {
        QList<QStandardItem*> row;
        row << new QStandardItem(QString::number(p.id))
            << new QStandardItem(p.name)
            << new QStandardItem(QString::number(p.price, 'f', 2) + " €")
            << new QStandardItem(QString::number(p.quantity))
            << new QStandardItem(p.expiryDate);

        if (p.quantity <= 5) {
            row[3]->setBackground(QColor("#ffebee"));
            row[3]->setForeground(QColor("#c62828"));
        }
        model->appendRow(row);
    }
}

void StockMedicineView::refreshTable() {
    populateTable(ProductDAO::getByType(TypeMedicine));
}

void StockMedicineView::onSearchChanged(const QString &text) {
    auto all = ProductDAO::search(text);
    QVector<Product> filtered;
    for (const auto &p : all) if (p.type == TypeMedicine) filtered.append(p);
    populateTable(filtered);
}

int StockMedicineView::getSelectedId() const {
    auto idx = tableView->selectionModel()->selectedRows();
    return idx.isEmpty() ? -1 : model->item(idx.first().row(), 0)->text().toInt();
}

void StockMedicineView::onAddClicked() {
    ProductDialog dlg(TypeMedicine, false);
    if (dlg.exec() == QDialog::Accepted) {
        Product p = dlg.getProduct();
        p.type = TypeMedicine;
        p.tvaRate = 0.10;
        if (ProductDAO::add(p)) refreshTable();
        else QMessageBox::critical(this, "Erreur", "Impossible d'ajouter le médicament.");
    }
}

void StockMedicineView::onEditClicked() {
    int id = getSelectedId();
    if (id == -1) {
        QMessageBox::warning(this, "Info", "Sélectionnez un médicament.");
        return;
    }
    Product current = ProductDAO::getById(id);
    if (current.type != TypeMedicine) {
        QMessageBox::warning(this, "Erreur", "Produit incompatible avec cette section.");
        return;
    }

    ProductDialog dlg(TypeMedicine, true, current);
    if (dlg.exec() == QDialog::Accepted) {
        Product p = dlg.getProduct();
        p.id = id;
        p.type = TypeMedicine;
        if (ProductDAO::update(p)) refreshTable();
        else QMessageBox::critical(this, "Erreur", "Impossible de modifier le médicament.");
    }
}

void StockMedicineView::onDeleteClicked() {
    int id = getSelectedId();
    if (id == -1) {
        QMessageBox::warning(this, "Info", "Sélectionnez un médicament.");
        return;
    }
    if (QMessageBox::question(this, "Confirmation", "Supprimer ce médicament ?") == QMessageBox::Yes) {
        if (ProductDAO::remove(id)) refreshTable();
        else QMessageBox::critical(this, "Erreur", "Impossible de supprimer le médicament.");
    }
}