#ifndef PATIENTDIALOG_H
#define PATIENTDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QDateEdit>
#include <QComboBox>
#include <QTextEdit>
#include <QPushButton>
#include "data/patientdao.h"

class PatientDialog : public QDialog {
    Q_OBJECT
public:
    explicit PatientDialog(bool isEdit, const Patient &p = {}, QWidget *parent = nullptr);
    Patient getPatient() const;

private:
    void setupUI();
    bool validateInputs();

    QLineEdit *editFirstName, *editLastName, *editPhone, *editEmail, *editAddress;
    QDateEdit *editDob;
    QComboBox *comboBloodType;
    QTextEdit *editNotes;
    QPushButton *btnSave, *btnCancel;
    Patient m_patient;
    bool m_isEdit;
};

#endif // PATIENTDIALOG_H