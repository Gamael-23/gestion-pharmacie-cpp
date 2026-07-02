#include "stockview.h"
#include "productdialog.h"
#include "data/productdao.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QDebug>
#include <QLabel>

StockView::StockView(ProductType filterType, QWidget *parent)
    : QWidget(parent), m_filterType(filterType) {

    // Titre dynamique selon le mode
    m_title = (filterType == TypeMarket) ? "🛍️ Stock Market (Parapharmacie)" : "💊 Stock Pharmacie (Médicaments)";

    setupUI();
    refreshTable();
}

void StockView::setupUI() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(16);

    // En-tête dynamique
    auto *headerLayout = new QHBoxLayout;
    auto *titleLabel = new QLabel(m_title);
    titleLabel->setStyleSheet("font-size: 26px; font-weight: bold; color: #ecf0f1;");
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();
    mainLayout->addLayout(headerLayout);

    // Barre de recherche
    searchBar = new QLineEdit;
    searchBar->setPlaceholderText(" Rechercher un produit...");
    searchBar->setStyleSheet("padding: 8px; font-size: 14px; border-radius: 6px;");
    mainLayout->addWidget(searchBar);

    // Boutons d'action
    auto *btnLayout = new QHBoxLayout;
    btnAdd = new QPushButton("➕ Ajouter");
    btnAdd->setObjectName("primaryBtn");
    btnEdit = new QPushButton("✏️ Modifier");
    btnDelete = new QPushButton("🗑️ Supprimer");
    btnLayout->addWidget(btnAdd);
    btnLayout->addWidget(btnEdit);
    btnLayout->addWidget(btnDelete);
    mainLayout->addLayout(btnLayout);

    // Tableau
    tableView = new QTableView;
    tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableView->setSortingEnabled(true);
    tableView->setStyleSheet("background-color: #2c3e50; alternate-background-color: #34495e;");
    mainLayout->addWidget(tableView);

    // Connexions
    connect(searchBar, &QLineEdit::textChanged, this, &StockView::onSearchChanged);
    connect(btnAdd, &QPushButton::clicked, this, &StockView::onAddClicked);
    connect(btnEdit, &QPushButton::clicked, this, &StockView::onEditClicked);
    connect(btnDelete, &QPushButton::clicked, this, &StockView::onDeleteClicked);
}

void StockView::populateTable(const QVector<Product> &products) {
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

        // Alerte stock faible
        if (p.quantity <= 5) {
            row[3]->setBackground(QColor("#ffebee"));
            row[3]->setForeground(QColor("#c62828"));
        }
        model->appendRow(row);
    }
}

void StockView::refreshTable() {
    // ✅ Utilise le filtre par type
    auto products = ProductDAO::getByType(m_filterType);
    populateTable(products);
}

void StockView::onSearchChanged(const QString &text) {
    auto all = ProductDAO::search(text);
    // ✅ Filtre manuellement les résultats pour ne garder que le bon type
    QVector<Product> filtered;
    for (const auto &p : all) {
        if (p.type == m_filterType) filtered.append(p);
    }
    populateTable(filtered);
}

int StockView::getSelectedId() const {
    auto idx = tableView->selectionModel()->selectedRows();
    return idx.isEmpty() ? -1 : model->item(idx.first().row(), 0)->text().toInt();
}

void StockView::onAddClicked() {
    ProductDialog dlg(false);
    // On force le type dans le dialogue (à améliorer plus tard pour désactiver le combo)
    if (m_filterType == TypeMarket) {
        // Logique pour pré-sélectionner Market si besoin
    }

    if (dlg.exec() == QDialog::Accepted) {
        Product p = dlg.getProduct();
        p.type = m_filterType; // ✅ FORCE LE TYPE POUR ÉVITER LES MÉLANGES
        if (ProductDAO::add(p)) {
            qInfo() << "[StockView] Produit ajouté";
            refreshTable();
        } else {
            QMessageBox::critical(this, "Erreur", "Impossible d'ajouter le produit.");
        }
    }
}

void StockView::onEditClicked() {
    int id = getSelectedId();
    if (id == -1) {
        QMessageBox::warning(this, "Info", "Sélectionnez un produit à modifier.");
        return;
    }

    Product currentProduct = ProductDAO::getById(id);
    // Sécurité : vérifie que le produit appartient bien à cette vue
    if (currentProduct.type != m_filterType) {
        QMessageBox::warning(this, "Erreur", "Vous ne pouvez modifier que les produits de cette section.");
        return;
    }

    ProductDialog dlg(true, currentProduct);
    if (dlg.exec() == QDialog::Accepted) {
        Product p = dlg.getProduct();
        p.id = id;
        p.type = m_filterType; // ✅ FORCE LE TYPE
        if (ProductDAO::update(p)) {
            qInfo() << "[StockView] Produit modifié";
            refreshTable();
        } else {
            QMessageBox::critical(this, "Erreur", "Impossible de modifier le produit.");
        }
    }
}

void StockView::onDeleteClicked() {
    int id = getSelectedId();
    if (id == -1) {
        QMessageBox::warning(this, "Info", "Sélectionnez un produit à supprimer.");
        return;
    }
    if (QMessageBox::question(this, "Confirmation", "Supprimer ce produit définitivement ?") == QMessageBox::Yes) {
        if (ProductDAO::remove(id)) {
            qInfo() << "[StockView] Produit supprimé";
            refreshTable();
        } else {
            QMessageBox::critical(this, "Erreur", "Impossible de supprimer le produit.");
        }
    }
}