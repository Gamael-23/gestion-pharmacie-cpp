#ifndef PRODUCTDAO_H
#define PRODUCTDAO_H

#include <QString>
#include <QDate>
#include <QVector>

// Enum pour le type de produit
enum ProductType {
    TypeMedicine = 0,  // 💊 Médicament (TVA réduite 10%)
    TypeMarket = 1     // 🛍️ Market / Parapharmacie (TVA normale 20%)
};

struct Product {
    int id = 0;
    QString name;
    double price = 0.0;           // Prix Hors Taxe (HT)
    int quantity = 0;
    QString expiryDate;
    QString supplier;
    QString barcode;
    QString category;             // Sous-catégorie (ex: "Antalgiques", "Hygiène & Beauté")

    // Champs PharmaMarket
    ProductType type = TypeMedicine;
    double tvaRate = 0.10;        // 10% par défaut pour médicaments
};

class ProductDAO {
public:
    // Recherche par code-barres (pour le scanner)
    static Product getByBarcode(const QString &barcode);

    // CRUD de base
    static bool add(const Product &p);
    static bool update(const Product &p);
    static bool remove(int id);
    static QVector<Product> getAll();
    static QVector<Product> search(const QString &term);
    static Product getById(int id);

    // Filtrage par type (Pharma vs Market)
    static QVector<Product> getByType(ProductType type);
};

#endif // PRODUCTDAO_H