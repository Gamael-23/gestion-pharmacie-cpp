#include "loginwindow.h"
#include "../core/session.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <QDebug>  // ← AJOUTÉ : pour qDebug()

LoginWindow::LoginWindow(QWidget *parent) : QDialog(parent) {
    setupUI();
    setWindowTitle("Authentification - PharmaManager");
    setFixedSize(400, 250);
}

void LoginWindow::setupUI() {
    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(20);
    layout->setContentsMargins(30, 30, 30, 30);

    // En-tête
    QLabel *logo = new QLabel("💊 PharmaManager");
    logo->setAlignment(Qt::AlignCenter);
    logo->setStyleSheet("font-size: 24px; font-weight: bold; color: #2c3e50;");
    layout->addWidget(logo);

    // Formulaire
    auto *form = new QFormLayout;
    form->setSpacing(10);

    editUser = new QLineEdit;
    editUser->setPlaceholderText("Identifiant");
    editUser->setFixedHeight(35);
    editUser->setStyleSheet("padding: 5px; border-radius: 4px; border: 1px solid #ccc;");

    editPass = new QLineEdit;
    editPass->setPlaceholderText("Mot de passe");
    editPass->setEchoMode(QLineEdit::Password);
    editPass->setFixedHeight(35);
    editPass->setStyleSheet("padding: 5px; border-radius: 4px; border: 1px solid #ccc;");

    form->addRow("Utilisateur:", editUser);
    form->addRow("Mot de passe:", editPass);
    layout->addLayout(form);

    // Bouton
    QPushButton *btnLogin = new QPushButton("Se connecter");
    btnLogin->setFixedHeight(40);
    btnLogin->setObjectName("primaryBtn");
    btnLogin->setCursor(Qt::PointingHandCursor);
    layout->addWidget(btnLogin);

    // Message d'erreur
    labelError = new QLabel("");
    labelError->setStyleSheet("color: #e74c3c; font-size: 12px;");
    labelError->setAlignment(Qt::AlignCenter);
    layout->addWidget(labelError);

    connect(btnLogin, &QPushButton::clicked, this, &LoginWindow::onLoginClicked);
}

void LoginWindow::onLoginClicked() {
    QString u = editUser->text().trimmed();
    QString p = editPass->text();

    qDebug() << "[Login] Tentative avec user:" << u << "pass:" << p;

    if (u == "admin" && p == "admin") {
        qDebug() << "[Login] Succès admin";
        Session::instance().login(u, "admin");
        accept();
    }
    else if (u == "caissier" && p == "caissier") {
        qDebug() << "[Login] Succès caissier";
        Session::instance().login(u, "caissier");
        accept();
    }
    else {
        qDebug() << "[Login] Échec";
        labelError->setText("⚠️ Identifiant ou mot de passe incorrect");
        editPass->clear();
        editPass->setFocus();
    }
}