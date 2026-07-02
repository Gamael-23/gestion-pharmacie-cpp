#include "patientdao.h"
#include "database.h"
#include <QSqlQuery>
#include <QDebug>

// Helper pour mapper une ligne SQL vers la struct Patient
static Patient mapRow(QSqlQuery &q) {
    Patient p;
    p.id = q.value("id").toInt();
    p.firstName = q.value("first_name").toString();
    p.lastName = q.value("last_name").toString();
    p.phone = q.value("phone").toString();
    p.email = q.value("email").toString();
    p.dateOfBirth = QDate::fromString(q.value("date_of_birth").toString(), "yyyy-MM-dd");
    p.bloodType = q.value("blood_type").toString();
    p.address = q.value("address").toString();
    p.notes = q.value("notes").toString();
    return p;
}

QVector<Patient> PatientDAO::getAll() {
    QVector<Patient> list;
    QSqlQuery q(Database::getConnection());
    if (q.exec("SELECT * FROM patients ORDER BY last_name, first_name")) {
        while (q.next()) list.append(mapRow(q));
    } else {
        qWarning() << "[PatientDAO] Erreur getAll:" << q.lastError().text();
    }
    return list;
}

QVector<Patient> PatientDAO::search(const QString &term) {
    QVector<Patient> list;
    QSqlQuery q(Database::getConnection());
    q.prepare("SELECT * FROM patients WHERE first_name LIKE :t OR last_name LIKE :t OR phone LIKE :t OR email LIKE :t ORDER BY last_name, first_name");
    q.bindValue(":t", "%" + term + "%");
    if (q.exec()) {
        while (q.next()) list.append(mapRow(q));
    } else {
        qWarning() << "[PatientDAO] Erreur search:" << q.lastError().text();
    }
    return list;
}

bool PatientDAO::add(const Patient &p) {
    QSqlQuery q(Database::getConnection());
    q.prepare("INSERT INTO patients (first_name, last_name, phone, email, date_of_birth, blood_type, address, notes) "
              "VALUES (:fn, :ln, :ph, :em, :dob, :bt, :addr, :notes)");
    q.bindValue(":fn", p.firstName); q.bindValue(":ln", p.lastName);
    q.bindValue(":ph", p.phone); q.bindValue(":em", p.email);
    q.bindValue(":dob", p.dateOfBirth.toString("yyyy-MM-dd"));
    q.bindValue(":bt", p.bloodType); q.bindValue(":addr", p.address);
    q.bindValue(":notes", p.notes);

    if (!q.exec()) {
        qWarning() << "[PatientDAO] Erreur add:" << q.lastError().text();
        return false;
    }
    return true;
}

bool PatientDAO::update(const Patient &p) {
    QSqlQuery q(Database::getConnection());
    q.prepare("UPDATE patients SET first_name=:fn, last_name=:ln, phone=:ph, email=:em, "
              "date_of_birth=:dob, blood_type=:bt, address=:addr, notes=:notes WHERE id=:id");
    q.bindValue(":id", p.id); q.bindValue(":fn", p.firstName); q.bindValue(":ln", p.lastName);
    q.bindValue(":ph", p.phone); q.bindValue(":em", p.email);
    q.bindValue(":dob", p.dateOfBirth.toString("yyyy-MM-dd"));
    q.bindValue(":bt", p.bloodType); q.bindValue(":addr", p.address);
    q.bindValue(":notes", p.notes);

    if (!q.exec()) {
        qWarning() << "[PatientDAO] Erreur update:" << q.lastError().text();
        return false;
    }
    return true;
}

bool PatientDAO::remove(int id) {
    QSqlQuery q(Database::getConnection());
    q.prepare("DELETE FROM patients WHERE id=:id");
    q.bindValue(":id", id);

    if (!q.exec()) {
        qWarning() << "[PatientDAO] Erreur remove:" << q.lastError().text();
        return false;
    }
    return true;
}

Patient PatientDAO::getById(int id) {
    QSqlQuery q(Database::getConnection());
    q.prepare("SELECT * FROM patients WHERE id=:id");
    q.bindValue(":id", id);

    if (q.exec() && q.next()) {
        return mapRow(q);
    }
    qWarning() << "[PatientDAO] Erreur getById:" << q.lastError().text();
    return Patient{};
}