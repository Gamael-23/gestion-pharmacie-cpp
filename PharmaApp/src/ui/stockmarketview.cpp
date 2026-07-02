#include "stockmarketview.h"
#include "productdialog.h"
#include "data/productdao.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QLabel>

StockMarketView::StockMarketView(QWidget *parent) : QWidget(parent) {
    setupUI();
    refreshTable();
}

void StockMarketView::setupUI() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(16);

    mainLayout->addWidget(new QLabel("<h1>🛍️ Stock Market (Parapharmacie)</h1>"));

    searchBar = new QLineEdit;
    searchBar->setPlaceholderText("Rechercher un produit Market...");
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

    connect(searchBar, &QLineEdit::textChanged, this, &StockMarketView::onSearchChanged);
    connect(btnAdd, &QPushButton::clicked, this, &StockMarketView::onAddClicked);
    connect(btnEdit, &QPushButton::clicked, this, &StockMarketView::onEditClicked);
    connect(btnDelete, &QPushButton::clicked, this, &StockMarketView::onDeleteClicked);
}

void StockMarketView::populateTable(const QVector<Product> &products) {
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

void StockMarketView::refreshTable() {
    populateTable(ProductDAO::getByType(TypeMarket));
}

void StockMarketView::onSearchChanged(const QString &text) {
    auto all = ProductDAO::search(text);
    QVector<Product> filtered;
    for (const auto &p : all) if (p.type == TypeMarket) filtered.append(p);
    populateTable(filtered);
}

int StockMarketView::getSelectedId() const {
    auto idx = tableView->selectionModel()->selectedRows();
    return idx.isEmpty() ? -1 : model->item(idx.first().row(), 0)->text().toInt();
}

void StockMarketView::onAddClicked() {
   ProductDialog dlg(TypeMarket, false);
    if (dlg.exec() == QDialog::Accepted) {
        Product p = dlg.getProduct();
        p.type = TypeMarket;
        p.tvaRate = 0.20;
        if (ProductDAO::add(p)) refreshTable();
        else QMessageBox::critical(this, "Erreur", "Impossible d'ajouter le produit.");
    }
}

void StockMarketView::onEditClicked() {
    int id = getSelectedId();
    if (id == -1) {
        QMessageBox::warning(this, "Info", "Sélectionnez un produit Market.");
        return;
    }
    Product current = ProductDAO::getById(id);
    if (current.type != TypeMarket) {
        QMessageBox::warning(this, "Erreur", "Produit incompatible avec cette section.");
        return;
    }

    ProductDialog dlg(TypeMarket, true, current);
    if (dlg.exec() == QDialog::Accepted) {
        Product p = dlg.getProduct();
        p.id = id;
        p.type = TypeMarket;
        if (ProductDAO::update(p)) refreshTable();
        else QMessageBox::critical(this, "Erreur", "Impossible de modifier le produit.");
    }
}

void StockMarketView::onDeleteClicked() {
    int id = getSelectedId();
    if (id == -1) {
        QMessageBox::warning(this, "Info", "Sélectionnez un produit Market.");
        return;
    }
    if (QMessageBox::question(this, "Confirmation", "Supprimer ce produit Market ?") == QMessageBox::Yes) {
        if (ProductDAO::remove(id)) refreshTable();
        else QMessageBox::critical(this, "Erreur", "Impossible de supprimer le produit.");
    }
}