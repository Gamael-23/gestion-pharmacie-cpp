#include "productdao.h"
#include "database.h"
#include <QSqlQuery>
#include <QDebug>

// Helper pour mapper une ligne SQL vers Product
static Product mapRow(QSqlQuery &q) {
    Product p;
    p.id = q.value("id").toInt();
    p.name = q.value("name").toString();
    p.price = q.value("price").toDouble();
    p.quantity = q.value("quantity").toInt();
    p.supplier = q.value("supplier").toString();
    p.barcode = q.value("barcode").toString();
    p.expiryDate = q.value("expiry_date").toString();
    p.type = static_cast<ProductType>(q.value("type").toInt());
    p.tvaRate = q.value("tva_rate").toDouble();
    p.category = q.value("category").toString();
    return p;
}

bool ProductDAO::add(const Product &p) {
    QSqlQuery q(Database::getConnection());
    q.prepare("INSERT INTO products (name, price, quantity, supplier, barcode, expiry_date, type, tva_rate, category) "
              "VALUES (:name, :price, :qty, :sup, :code, :exp, :type, :tva, :cat)");
    q.bindValue(":name", p.name); q.bindValue(":price", p.price);
    q.bindValue(":qty", p.quantity); q.bindValue(":sup", p.supplier);
    q.bindValue(":code", p.barcode); q.bindValue(":exp", p.expiryDate);
    q.bindValue(":type", static_cast<int>(p.type));
    q.bindValue(":tva", p.tvaRate);
    q.bindValue(":cat", p.category);

    if (!q.exec()) {
        qWarning() << "[ProductDAO] Erreur add:" << q.lastError().text();
        return false;
    }
    return true;
}

bool ProductDAO::update(const Product &p) {
    QSqlQuery q(Database::getConnection());
    q.prepare("UPDATE products SET name=:name, price=:price, quantity=:qty, "
              "supplier=:sup, barcode=:code, expiry_date=:exp, type=:type, "
              "tva_rate=:tva, category=:cat WHERE id=:id");
    q.bindValue(":id", p.id); q.bindValue(":name", p.name);
    q.bindValue(":price", p.price); q.bindValue(":qty", p.quantity);
    q.bindValue(":sup", p.supplier); q.bindValue(":code", p.barcode);
    q.bindValue(":exp", p.expiryDate);
    q.bindValue(":type", static_cast<int>(p.type));
    q.bindValue(":tva", p.tvaRate);
    q.bindValue(":cat", p.category);

    if (!q.exec()) {
        qWarning() << "[ProductDAO] Erreur update:" << q.lastError().text();
        return false;
    }
    return true;
}

bool ProductDAO::remove(int id) {
    QSqlQuery q(Database::getConnection());
    q.prepare("DELETE FROM products WHERE id=:id");
    q.bindValue(":id", id);

    if (!q.exec()) {
        qWarning() << "[ProductDAO] Erreur remove:" << q.lastError().text();
        return false;
    }
    return true;
}

QVector<Product> ProductDAO::getAll() {
    QVector<Product> list;
    QSqlQuery q(Database::getConnection());
    if (q.exec("SELECT * FROM products ORDER BY name")) {
        while (q.next()) list.append(mapRow(q));
    } else {
        qWarning() << "[ProductDAO] Erreur getAll:" << q.lastError().text();
    }
    return list;
}

QVector<Product> ProductDAO::search(const QString &term) {
    QVector<Product> list;
    QSqlQuery q(Database::getConnection());
    q.prepare("SELECT * FROM products WHERE name LIKE :t OR barcode LIKE :t ORDER BY name");
    q.bindValue(":t", "%" + term + "%");
    if (q.exec()) {
        while (q.next()) list.append(mapRow(q));
    } else {
        qWarning() << "[ProductDAO] Erreur search:" << q.lastError().text();
    }
    return list;
}

Product ProductDAO::getById(int id) {
    QSqlQuery q(Database::getConnection());
    q.prepare("SELECT * FROM products WHERE id=:id");
    q.bindValue(":id", id);
    if (q.exec() && q.next()) return mapRow(q);
    qWarning() << "[ProductDAO] Erreur getById:" << q.lastError().text();
    return Product{};
}

QVector<Product> ProductDAO::getByType(ProductType type) {
    QVector<Product> list;
    QSqlQuery q(Database::getConnection());
    q.prepare("SELECT * FROM products WHERE type = :t ORDER BY name");
    q.bindValue(":t", static_cast<int>(type));

    if (q.exec()) {
        while (q.next()) list.append(mapRow(q));
    } else {
        qWarning() << "[ProductDAO] Erreur getByType:" << q.lastError().text();
    }
    return list;
}

Product ProductDAO::getByBarcode(const QString &barcode) {
    QSqlQuery q(Database::getConnection());
    q.prepare("SELECT * FROM products WHERE barcode = :bc");
    q.bindValue(":bc", barcode);
    if (q.exec() && q.next()) return mapRow(q);
    // Pas de warning ici : un code-barres inconnu n'est pas une erreur
    return Product{};
}