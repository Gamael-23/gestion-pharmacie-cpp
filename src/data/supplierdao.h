#ifndef SUPPLIERDAO_H
#define SUPPLIERDAO_H

#include <QVector>
#include <QString>

struct Supplier {
    int id = 0;
    QString name, contact, phone, email, address;
};

class SupplierDAO {
public:
    static QVector<Supplier> getAll();
    static bool add(const Supplier &s);
    static bool update(const Supplier &s);
    static bool remove(int id);
    static Supplier getById(int id);
};

#endif // SUPPLIERDAO_H