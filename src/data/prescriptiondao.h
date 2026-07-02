#ifndef PRESCRIPTIONDAO_H
#define PRESCRIPTIONDAO_H

#include <QVector>
#include <QString>
#include <QDate>

struct PrescriptionItem {
    int productId = 0;
    QString productName;
    QString dosage;
    QString duration;
    int quantity = 0;
};

struct Prescription {
    int id = 0;
    int patientId = 0;
    QString patientName;
    QString doctorName;
    QDate dateCreated;
    QString status; // "pending", "in_progress", "ready", "completed"
    QString priority; // "normal", "urgent"
    QString notes;
    QVector<PrescriptionItem> items;
};

class PrescriptionDAO {
public:
    static QVector<Prescription> getAll();
    static QVector<Prescription> getByStatus(const QString &status);
    static bool add(Prescription &p);
    static bool update(const Prescription &p);
    static bool updateStatus(int id, const QString &status);
    static bool remove(int id);
    static Prescription getById(int id);
    static int getPendingCount();
};

#endif // PRESCRIPTIONDAO_H