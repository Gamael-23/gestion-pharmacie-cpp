#include "saleview.h"
#include "data/productdao.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QDebug>
#include <QLabel>
#include <QPushButton>
#include <QApplication>

SaleView::SaleView(ProductType saleType, QWidget *parent)
    : QWidget(parent), m_saleType(saleType) {
    m_title = (saleType == TypeMarket) ? "🛍️ Caisse Market" : "💊 Caisse Pharmacie";
    setupUI();
}

void SaleView::setupUI() {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(16);

    // En-tête
    auto *headerLayout = new QHBoxLayout;
    auto *titleLabel = new QLabel(m_title);
    titleLabel->setStyleSheet("font-size: 26px; font-weight: bold; color: #ecf0f1;");
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();
    layout->addLayout(headerLayout);

    // 📡 ZONE SCANNER CODE-BARRES (prioritaire)
    scanInput = new QLineEdit;
    scanInput->setPlaceholderText("📡 Scanner un code-barres (ou taper)...");
    scanInput->setStyleSheet("padding: 12px; font-size: 16px; border-radius: 8px; background: #2c3e50; color: white; border: 2px solid #3498db;");
    layout->addWidget(scanInput);

    // 🔍 Zone Recherche manuelle
    auto *searchLayout = new QHBoxLayout;
    searchBar = new QLineEdit;
    searchBar->setPlaceholderText("🔍 Recherche par nom...");
    searchBar->setStyleSheet("padding: 10px; font-size: 15px; border-radius: 8px;");
    QPushButton *btnAdd = new QPushButton("➕ Ajouter au panier");
    btnAdd->setObjectName("primaryBtn");
    searchLayout->addWidget(searchBar);
    searchLayout->addWidget(btnAdd);
    layout->addLayout(searchLayout);

    // Tableau Panier
    cartTable = new QTableWidget(0, 5);
    cartTable->setHorizontalHeaderLabels({"Type", "Produit", "Qté", "Prix Unit. TTC", "Total Ligne TTC"});
    cartTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    cartTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    cartTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    cartTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    cartTable->setAlternatingRowColors(true);
    layout->addWidget(cartTable);

    // Zone Bas (Total + Actions)
    auto *bottomLayout = new QHBoxLayout;
    labelTotal = new QLabel("Total TTC: 0.00 €");
    labelTotal->setStyleSheet("font-size: 22px; font-weight: bold; color: #2ecc71;");
    bottomLayout->addStretch();
    bottomLayout->addWidget(labelTotal);

    btnClear = new QPushButton("🗑️ Vider");
    btnValidate = new QPushButton("✅ Valider la vente");
    btnValidate->setObjectName("primaryBtn");
    btnValidate->setStyleSheet("background-color: #27ae60; color: white; font-weight: bold; padding: 10px 20px; border-radius: 8px;");
    bottomLayout->addWidget(btnClear);
    bottomLayout->addWidget(btnValidate);
    layout->addLayout(bottomLayout);

    // Connexions
    connect(scanInput, &QLineEdit::returnPressed, this, &SaleView::onScanReturn);
    connect(searchBar, &QLineEdit::returnPressed, this, &SaleView::onSearchReturn);
    connect(btnAdd, &QPushButton::clicked, this, &SaleView::onAddToCart);
    connect(btnValidate, &QPushButton::clicked, this, &SaleView::onValidateSale);
    connect(btnClear, &QPushButton::clicked, this, [this]() {
        m_cart.clear();
        updateCartUI();
        focusScanInput();
    });

    focusScanInput();
}

void SaleView::focusScanInput() {
    if (scanInput) {
        scanInput->setFocus();
        scanInput->selectAll();
    }
}

void SaleView::onScanReturn() {
    if (!scanInput) return;

    QString bc = scanInput->text().trimmed();
    if (bc.isEmpty()) return;

    Product p = ProductDAO::getByBarcode(bc);

    if (p.id == 0) {
        QMessageBox::warning(this, "Code-barres inconnu", "Aucun produit trouvé avec ce code.");
        scanInput->clear();
        focusScanInput();
        return;
    }

    if (p.type != m_saleType) {
        QMessageBox::warning(this, "Section incorrecte", "Ce produit appartient à l'autre section.");
        scanInput->clear();
        focusScanInput();
        return;
    }

    if (p.quantity <= 0) {
        QMessageBox::warning(this, "Rupture de stock", "Ce produit n'est plus disponible.");
        scanInput->clear();
        focusScanInput();
        return;
    }

    addToCart(p.id, 1);
    QApplication::beep();
    scanInput->clear();
    focusScanInput();
}

void SaleView::onSearchReturn() { onAddToCart(); }

void SaleView::onAddToCart() {
    QString term = searchBar->text().trimmed();
    if (term.isEmpty()) return;

    auto products = ProductDAO::search(term);
    if (products.isEmpty()) {
        QMessageBox::warning(this, "Introuvable", "Aucun produit trouvé.");
        return;
    }

    Product foundProduct;
    bool found = false;
    for (const auto &p : products) {
        if (p.type == m_saleType) {
            foundProduct = p;
            found = true;
            break;
        }
    }

    if (!found) {
        QMessageBox::warning(this, "Type incorrect", "Ce produit n'appartient pas à cette section.");
        return;
    }

    if (foundProduct.quantity <= 0) {
        QMessageBox::warning(this, "Rupture", "Stock insuffisant.");
        return;
    }

    addToCart(foundProduct.id, 1);
    searchBar->clear();
    focusScanInput();
}

void SaleView::addToCart(int productId, int quantity) {
    for (auto &item : m_cart) {
        if (item.id == productId) {
            item.qty += quantity;
            item.total = item.qty * item.price;
            updateCartUI();
            return;
        }
    }

    Product p = ProductDAO::getById(productId);
    if (p.type != m_saleType) {
        QMessageBox::warning(this, "Erreur", "Type de produit incompatible.");
        return;
    }

    CartItem newItem;
    newItem.id = p.id;
    newItem.name = p.name;
    newItem.price = p.price;
    newItem.qty = quantity;
    newItem.tvaRate = p.tvaRate;
    newItem.type = p.type;
    newItem.total = newItem.qty * newItem.price;

    m_cart.push_back(newItem);
    updateCartUI();
}

// ✅ NOUVELLES MÉTHODES pour gérer +/- (évite UniqueConnection + lambdas)
void SaleView::onQtyPlus(int productId) {
    for (auto &c : m_cart) {
        if (c.id == productId) {
            c.qty++;
            c.total = c.qty * c.price;
            updateCartUI();
            return;
        }
    }
}

void SaleView::onQtyMinus(int productId) {
    for (auto &c : m_cart) {
        if (c.id == productId && c.qty > 1) {
            c.qty--;
            c.total = c.qty * c.price;
            updateCartUI();
            return;
        }
    }
}

void SaleView::updateCartUI() {
    cartTable->setRowCount(m_cart.size());
    int row = 0;
    double grandTotalTTC = 0;

    for (const auto &item : m_cart) {
        double lineTTC = item.total * (1 + item.tvaRate);
        double priceUnitTTC = item.price * (1 + item.tvaRate);
        int pid = item.id;

        // Col 0: Icône Type
        QString icon = (item.type == TypeMarket) ? "🛍️" : "💊";
        auto *typeItem = new QTableWidgetItem(icon);
        typeItem->setTextAlignment(Qt::AlignCenter);
        cartTable->setItem(row, 0, typeItem);

        // Col 1: Nom
        cartTable->setItem(row, 1, new QTableWidgetItem(item.name));

        // Col 2: Contrôle Qté (+ / -)
        QWidget *qtyWidget = new QWidget();
        QHBoxLayout *qtyLayout = new QHBoxLayout(qtyWidget);
        qtyLayout->setContentsMargins(2, 0, 2, 0);
        qtyLayout->setSpacing(2);

        // Bouton -
        QPushButton *btnMinus = new QPushButton("−");
        btnMinus->setFixedSize(26, 26);
        btnMinus->setProperty("productId", pid);  // ← Stocke l'ID dans la propriété
        btnMinus->setStyleSheet("QPushButton{background:#e74c3c; color:white; border-radius:4px; font-weight:bold; font-size:16px;} QPushButton:hover{background:#c0392b;} QPushButton:disabled{background:#95a5a6;}");
        btnMinus->setEnabled(item.qty > 1);

        // Label quantité
        QLabel *lblQty = new QLabel(QString::number(item.qty));
        lblQty->setAlignment(Qt::AlignCenter);
        lblQty->setProperty("productId", pid);
        lblQty->setStyleSheet("font-weight:bold; font-size:15px; min-width:24px;");

        // Bouton +
        QPushButton *btnPlus = new QPushButton("+");
        btnPlus->setFixedSize(26, 26);
        btnPlus->setProperty("productId", pid);
        btnPlus->setStyleSheet("QPushButton{background:#2ecc71; color:white; border-radius:4px; font-weight:bold; font-size:16px;} QPushButton:hover{background:#27ae60;}");

        qtyLayout->addWidget(btnMinus);
        qtyLayout->addWidget(lblQty);
        qtyLayout->addWidget(btnPlus);
        cartTable->setCellWidget(row, 2, qtyWidget);

        // Col 3: Prix Unit TTC
        cartTable->setItem(row, 3, new QTableWidgetItem(QString::number(priceUnitTTC, 'f', 2) + " €"));

        // Col 4: Total Ligne TTC
        cartTable->setItem(row, 4, new QTableWidgetItem(QString::number(lineTTC, 'f', 2) + " €"));

        grandTotalTTC += lineTTC;
        row++;

        // ✅ Connexions SÉCURISÉES via sender() + propriétés (pas de lambdas + UniqueConnection)
        connect(btnPlus, &QPushButton::clicked, this, [this]() {
            if (auto *btn = qobject_cast<QPushButton*>(sender())) {
                onQtyPlus(btn->property("productId").toInt());
            }
        });
        connect(btnMinus, &QPushButton::clicked, this, [this]() {
            if (auto *btn = qobject_cast<QPushButton*>(sender())) {
                onQtyMinus(btn->property("productId").toInt());
            }
        });
    }

    labelTotal->setText("Total TTC: " + QString::number(grandTotalTTC, 'f', 2) + " €");
}

void SaleView::updateTotal() { updateCartUI(); }

void SaleView::onValidateSale() {
    if (m_cart.isEmpty()) {
        QMessageBox::information(this, "Panier vide", "Ajoutez des produits avant de valider.");
        return;
    }

    QVector<SaleItem> itemsToSave;
    for (const auto &c : m_cart) {
        SaleItem s;
        s.productId = c.id;
        s.quantity = c.qty;
        s.unitPrice = c.price;
        s.totalLine = c.total * (1 + c.tvaRate);
        itemsToSave.append(s);
    }

    if (SaleDAO::addSale(itemsToSave)) {
        QMessageBox::information(this, "✅ Succès", "Vente enregistrée avec succès !");
        m_cart.clear();
        updateCartUI();
        focusScanInput();
    } else {
        qWarning() << "[SaleView] Échec enregistrement vente";
        QMessageBox::critical(this, "❌ Erreur", "Impossible de valider la vente.");
    }
}