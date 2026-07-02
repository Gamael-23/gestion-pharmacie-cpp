#include "supplierdao.h"
#include "database.h"
#include <QSqlQuery>
#include <QDebug>

static Supplier mapRow(QSqlQuery &q) {
    Supplier s;
    s.id = q.value(0).toInt();
    s.name = q.value(1).toString();
    s.contact = q.value(2).toString();
    s.phone = q.value(3).toString();
    s.email = q.value(4).toString();
    return s;
}

QVector<Supplier> SupplierDAO::getAll() {
    QVector<Supplier> list;
    QSqlQuery q(Database::getConnection());
    if (q.exec("SELECT id, name, contact, phone, email FROM suppliers ORDER BY name")) {
        while (q.next()) list << mapRow(q);
    } else {
        qWarning() << "[SupplierDAO] Erreur getAll:" << q.lastError().text();
    }
    return list;
}

bool SupplierDAO::add(const Supplier &s) {
    QSqlQuery q(Database::getConnection());
    q.prepare("INSERT INTO suppliers (name, contact, phone, email) VALUES (:n, :c, :p, :e)");
    q.bindValue(":n", s.name); q.bindValue(":c", s.contact);
    q.bindValue(":p", s.phone); q.bindValue(":e", s.email);
    return q.exec();
}

bool SupplierDAO::update(const Supplier &s) {
    QSqlQuery q(Database::getConnection());
    q.prepare("UPDATE suppliers SET name=:n, contact=:c, phone=:p, email=:e WHERE id=:id");
    q.bindValue(":id", s.id); q.bindValue(":n", s.name); q.bindValue(":c", s.contact);
    q.bindValue(":p", s.phone); q.bindValue(":e", s.email);
    return q.exec();
}

bool SupplierDAO::remove(int id) {
    QSqlQuery q(Database::getConnection());
    q.prepare("DELETE FROM suppliers WHERE id=:id");
    q.bindValue(":id", id);
    return q.exec();
}

Supplier SupplierDAO::getById(int id) {
    QSqlQuery q(Database::getConnection());
    q.prepare("SELECT id, name, contact, phone, email FROM suppliers WHERE id=:id");
    q.bindValue(":id", id);
    if (q.exec() && q.next()) return mapRow(q);
    return Supplier{};
}