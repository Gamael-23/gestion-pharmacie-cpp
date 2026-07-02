#ifndef PATIENTDAO_H
#define PATIENTDAO_H

#include <QVector>
#include <QString>
#include <QDate>

struct Patient {
    int id = 0;
    QString firstName;
    QString lastName;
    QString phone;
    QString email;
    QDate dateOfBirth;
    QString bloodType;
    QString address;
    QString notes;
};

class PatientDAO {
public:
    static QVector<Patient> getAll();
    static QVector<Patient> search(const QString &term);
    static bool add(const Patient &p);
    static bool update(const Patient &p);
    static bool remove(int id);
    static Patient getById(int id);
};

#endif // PATIENTDAO_H