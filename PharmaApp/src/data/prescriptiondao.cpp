#include "prescriptiondao.h"
#include "database.h"
#include <QSqlQuery>
#include <QVariant>
#include <QDebug>  // ← AJOUTÉ pour les logs d'erreur

static Prescription mapRow(QSqlQuery &q) {
    Prescription p;
    p.id = q.value(0).toInt();
    p.patientId = q.value(1).toInt();
    p.patientName = q.value(2).toString();
    p.doctorName = q.value(3).toString();
    p.dateCreated = QDate::fromString(q.value(4).toString(), "yyyy-MM-dd");
    p.status = q.value(5).toString();
    p.priority = q.value(6).toString();
    p.notes = q.value(7).toString();
    return p;
}

QVector<Prescription> PrescriptionDAO::getAll() {
    QVector<Prescription> list;
    QSqlQuery q(Database::getConnection());
    if (q.exec("SELECT pr.id, pr.patient_id, p.first_name || ' ' || p.last_name, "
               "pr.doctor_name, pr.date_created, pr.status, pr.priority, pr.notes "
               "FROM prescriptions pr LEFT JOIN patients p ON pr.patient_id = p.id "
               "ORDER BY pr.date_created DESC")) {
        while (q.next()) {
            Prescription p = mapRow(q);
            // Charger les items
            QSqlQuery itemQ(Database::getConnection());
            itemQ.prepare("SELECT pi.product_id, prod.name, pi.dosage, pi.duration, pi.quantity "
                          "FROM prescription_items pi LEFT JOIN products prod ON pi.product_id = prod.id "
                          "WHERE pi.prescription_id = :id");
            itemQ.bindValue(":id", p.id);
            if (itemQ.exec()) {
                while (itemQ.next()) {
                    PrescriptionItem item;
                    item.productId = itemQ.value(0).toInt();
                    item.productName = itemQ.value(1).toString();
                    item.dosage = itemQ.value(2).toString();
                    item.duration = itemQ.value(3).toString();
                    item.quantity = itemQ.value(4).toInt();
                    p.items.append(item);
                }
            } else {
                qWarning() << "[PrescriptionDAO] Erreur chargement items pour ordonnance #" << p.id << ":" << itemQ.lastError().text();
            }
            list.append(p);
        }
    } else {
        qWarning() << "[PrescriptionDAO] Erreur getAll:" << q.lastError().text();
    }
    return list;
}

QVector<Prescription> PrescriptionDAO::getByStatus(const QString &status) {
    QVector<Prescription> list;
    QSqlQuery q(Database::getConnection());
    q.prepare("SELECT pr.id, pr.patient_id, p.first_name || ' ' || p.last_name, "
              "pr.doctor_name, pr.date_created, pr.status, pr.priority, pr.notes "
              "FROM prescriptions pr LEFT JOIN patients p ON pr.patient_id = p.id "
              "WHERE pr.status = :status ORDER BY pr.date_created DESC");
    q.bindValue(":status", status);
    if (q.exec()) {
        while (q.next()) {
            Prescription p = mapRow(q);
            list.append(p);
        }
    } else {
        qWarning() << "[PrescriptionDAO] Erreur getByStatus:" << q.lastError().text();
    }
    return list;
}

bool PrescriptionDAO::add(Prescription &p) {
    // === DÉBUT TRANSACTION ===
    if (!Database::getConnection().transaction()) {
        qCritical() << "[PrescriptionDAO] Échec démarrage transaction";
        return false;
    }

    try {
        QSqlQuery q(Database::getConnection());
        q.prepare("INSERT INTO prescriptions (patient_id, doctor_name, status, priority, notes) "
                  "VALUES (:pid, :doc, :stat, :prio, :notes)");
        q.bindValue(":pid", p.patientId);
        q.bindValue(":doc", p.doctorName);
        q.bindValue(":stat", p.status);
        q.bindValue(":prio", p.priority);
        q.bindValue(":notes", p.notes);

        if (!q.exec()) {
            qWarning() << "[PrescriptionDAO] Erreur insert prescription:" << q.lastError().text();
            Database::getConnection().rollback();
            return false;
        }
        p.id = q.lastInsertId().toInt();

        // Ajouter les items
        QSqlQuery itemQ(Database::getConnection());
        itemQ.prepare("INSERT INTO prescription_items (prescription_id, product_id, dosage, duration, quantity) "
                      "VALUES (:presid, :prodid, :dos, :dur, :qty)");
        for (const auto &item : p.items) {
            itemQ.bindValue(":presid", p.id);
            itemQ.bindValue(":prodid", item.productId);
            itemQ.bindValue(":dos", item.dosage);
            itemQ.bindValue(":dur", item.duration);
            itemQ.bindValue(":qty", item.quantity);
            if (!itemQ.exec()) {
                qWarning() << "[PrescriptionDAO] Erreur insert prescription_item:" << itemQ.lastError().text();
                Database::getConnection().rollback();
                return false;
            }
        }

        // === COMMIT SI TOUT EST OK ===
        if (!Database::getConnection().commit()) {
            qCritical() << "[PrescriptionDAO] Échec commit transaction";
            Database::getConnection().rollback();
            return false;
        }
        return true;

    } catch (...) {
        qCritical() << "[PrescriptionDAO] Exception dans add";
        Database::getConnection().rollback();
        return false;
    }
}

bool PrescriptionDAO::update(const Prescription &p) {
    QSqlQuery q(Database::getConnection());
    q.prepare("UPDATE prescriptions SET patient_id=:pid, doctor_name=:doc, status=:stat, "
              "priority=:prio, notes=:notes WHERE id=:id");
    q.bindValue(":id", p.id);
    q.bindValue(":pid", p.patientId);
    q.bindValue(":doc", p.doctorName);
    q.bindValue(":stat", p.status);
    q.bindValue(":prio", p.priority);
    q.bindValue(":notes", p.notes);

    if (!q.exec()) {
        qWarning() << "[PrescriptionDAO] Erreur update:" << q.lastError().text();
        return false;
    }
    return true;
}

bool PrescriptionDAO::updateStatus(int id, const QString &status) {
    QSqlQuery q(Database::getConnection());
    q.prepare("UPDATE prescriptions SET status=:stat WHERE id=:id");
    q.bindValue(":id", id);
    q.bindValue(":stat", status);

    if (!q.exec()) {
        qWarning() << "[PrescriptionDAO] Erreur updateStatus:" << q.lastError().text();
        return false;
    }
    return true;
}

bool PrescriptionDAO::remove(int id) {
    QSqlQuery q(Database::getConnection());
    q.prepare("DELETE FROM prescriptions WHERE id=:id");
    q.bindValue(":id", id);

    if (!q.exec()) {
        qWarning() << "[PrescriptionDAO] Erreur remove:" << q.lastError().text();
        return false;
    }
    return true;
}

Prescription PrescriptionDAO::getById(int id) {
    QSqlQuery q(Database::getConnection());
    q.prepare("SELECT pr.id, pr.patient_id, p.first_name || ' ' || p.last_name, "
              "pr.doctor_name, pr.date_created, pr.status, pr.priority, pr.notes "
              "FROM prescriptions pr LEFT JOIN patients p ON pr.patient_id = p.id "
              "WHERE pr.id=:id");
    q.bindValue(":id", id);

    if (q.exec() && q.next()) {
        Prescription p = mapRow(q);
        // Charger les items
        QSqlQuery itemQ(Database::getConnection());
        itemQ.prepare("SELECT pi.product_id, prod.name, pi.dosage, pi.duration, pi.quantity "
                      "FROM prescription_items pi LEFT JOIN products prod ON pi.product_id = prod.id "
                      "WHERE pi.prescription_id = :id");
        itemQ.bindValue(":id", p.id);
        if (itemQ.exec()) {
            while (itemQ.next()) {
                PrescriptionItem item;
                item.productId = itemQ.value(0).toInt();
                item.productName = itemQ.value(1).toString();
                item.dosage = itemQ.value(2).toString();
                item.duration = itemQ.value(3).toString();
                item.quantity = itemQ.value(4).toInt();
                p.items.append(item);
            }
        } else {
            qWarning() << "[PrescriptionDAO] Erreur chargement items pour ordonnance #" << p.id << ":" << itemQ.lastError().text();
        }
        return p;
    } else {
        if (q.lastError().isValid()) {
            qWarning() << "[PrescriptionDAO] Erreur getById:" << q.lastError().text();
        }
        return Prescription{};
    }
}

int PrescriptionDAO::getPendingCount() {
    QSqlQuery q(Database::getConnection());
    if (q.exec("SELECT COUNT(*) FROM prescriptions WHERE status='pending'")) {
        return q.next() ? q.value(0).toInt() : 0;
    }
    qWarning() << "[PrescriptionDAO] Erreur getPendingCount:" << q.lastError().text();
    return 0;
}