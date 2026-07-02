#ifndef SALEVIEW_H
#define SALEVIEW_H

#include <QWidget>
#include <QLineEdit>
#include <QTableWidget>
#include <QLabel>
#include <QPushButton>
#include <QVector>
#include <QMessageBox>
#include <QHBoxLayout>
#include "data/productdao.h"
#include "data/saledao.h"

// Structure pour un article dans le panier
struct CartItem {
    int id = 0;
    QString name;
    double price = 0.0;       // Prix HT
    double tvaRate = 0.0;
    ProductType type = TypeMedicine;
    int qty = 1;
    double total = 0.0;       // Total Ligne HT
};

class SaleView : public QWidget {
    Q_OBJECT
public:
    // Constructeur avec type de vente (Pharma ou Market)
    explicit SaleView(ProductType saleType, QWidget *parent = nullptr);

private slots:
    // Slots existants
    void onSearchReturn();
    void onAddToCart();
    void onValidateSale();
    void onScanReturn();

    // ✅ NOUVEAUX : Gestion des boutons +/- quantité (évite UniqueConnection + lambdas)
    void onQtyPlus(int productId);
    void onQtyMinus(int productId);

private:
    void setupUI();
    void addToCart(int productId, int quantity);
    void updateCartUI();
    void updateTotal();
    void focusScanInput();

    // Widgets UI
    QLineEdit *searchBar = nullptr;
    QLineEdit *scanInput = nullptr;
    QTableWidget *cartTable = nullptr;
    QLabel *labelTotal = nullptr;
    QPushButton *btnClear = nullptr;
    QPushButton *btnValidate = nullptr;

    // Données
    QVector<CartItem> m_cart;
    ProductType m_saleType = TypeMedicine;
    QString m_title;
};

#endif // SALEVIEW_H