#ifndef PRODUCTDIALOG_H
#define PRODUCTDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QDateEdit>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QTextEdit>
#include <QPushButton>
#include "data/productdao.h"

class ProductDialog : public QDialog {
    Q_OBJECT
public:
    // ← NOUVEAU : on force le type (Pharma ou Market) à l'ouverture
    explicit ProductDialog(ProductType type, bool isEdit, const Product &p = {}, QWidget *parent = nullptr);
    Product getProduct() const;

private:
    void setupUI();
    void loadSuppliers();
    bool validateInputs();

    QLineEdit *editName, *editPrice, *editQuantity, *editSupplier, *editBarcode;
    QDateEdit *editExpiry;
    QComboBox *comboCategory;
    QComboBox *comboSupplier;    // ← Remplace comboType
    QDoubleSpinBox *spinTVA;
    QPushButton *btnSave, *btnCancel;
    Product m_product;
    ProductType m_forcedType;       // ← Mémorise la branche
    bool m_isEdit;
};

#endif // PRODUCTDIALOG_H