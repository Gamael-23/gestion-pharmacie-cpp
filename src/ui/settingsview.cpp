#include "settingsview.h"
#include "data/database.h"
#include <QFile>
#include <QDir>
#include <QCoreApplication>
#include <QMessageBox>
#include <QFileDialog>
#include <QDebug>

SettingsView::SettingsView(QWidget *parent) : QWidget(parent) {
    setupUI();
}

void SettingsView::setupUI() {
    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(20);
    layout->setContentsMargins(40, 40, 40, 40);

    QLabel *title = new QLabel("<h1>⚙️ Paramètres & Maintenance</h1>");
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    QLabel *info = new QLabel("Version 1.0.0 | Base de données : SQLite | Développé pour gestion pharmacie");
    info->setAlignment(Qt::AlignCenter);
    info->setStyleSheet("color: #7f8c8d; font-size: 13px;");
    layout->addWidget(info);

    auto *btnLayout = new QHBoxLayout;
    btnLayout->setSpacing(15);

    QPushButton *btnBackup = new QPushButton("💾 Sauvegarder la base");
    QPushButton *btnRestore = new QPushButton("📂 Restaurer une sauvegarde");
    QPushButton *btnClear = new QPushButton("🗑️ Réinitialiser les données");

    btnBackup->setObjectName("primaryBtn");
    btnRestore->setStyleSheet("background-color: #3498db; color: white; border:none; padding:10px 20px; border-radius:6px;");
    btnClear->setStyleSheet("background-color: #e74c3c; color: white; border:none; padding:10px 20px; border-radius:6px;");

    btnLayout->addWidget(btnBackup);
    btnLayout->addWidget(btnRestore);
    btnLayout->addWidget(btnClear);
    layout->addLayout(btnLayout);

    layout->addStretch();

    connect(btnBackup, &QPushButton::clicked, this, &SettingsView::onBackupClicked);
    connect(btnRestore, &QPushButton::clicked, this, &SettingsView::onRestoreClicked);
    connect(btnClear, &QPushButton::clicked, this, &SettingsView::onClearDataClicked);
}

void SettingsView::onBackupClicked() {
    QString dbPath = QCoreApplication::applicationDirPath() + "/pharma.db";

    if (!QFile::exists(dbPath)) {
        QMessageBox::warning(this, "Erreur", "Base de données introuvable.");
        qWarning() << "[SettingsView] Backup: fichier source inexistant:" << dbPath;
        return;
    }

    QString backupPath = QFileDialog::getSaveFileName(this, "Sauvegarder la base de données",
                                                      "pharma_backup.db", "SQLite Database (*.db)");
    if (backupPath.isEmpty()) return;

    QFile sourceFile(dbPath);
    QFile destFile(backupPath);

    // Fermer la connexion DB avant copie
    Database::getConnection().close();

    if (sourceFile.copy(backupPath)) {
        Database::initialize();
        QMessageBox::information(this, "Succès", "Sauvegarde créée :\n" + backupPath);
        qInfo() << "[SettingsView] Backup réussi:" << backupPath;
    } else {
        Database::initialize();
        qWarning() << "[SettingsView] Échec backup:" << sourceFile.errorString();
        QMessageBox::warning(this, "Erreur", "Impossible de créer la sauvegarde.\n\n" + sourceFile.errorString());
    }
}

void SettingsView::onRestoreClicked() {
    QString backupPath = QFileDialog::getOpenFileName(this, "Restaurer une sauvegarde",
                                                      "", "SQLite Database (*.db)");
    if (backupPath.isEmpty()) return;

    if (!QFile::exists(backupPath)) {
        QMessageBox::warning(this, "Erreur", "Fichier de sauvegarde introuvable.");
        return;
    }

    QString dbPath = QCoreApplication::applicationDirPath() + "/pharma.db";

    if (QMessageBox::question(this, "Confirmation",
                              "Remplacer la base actuelle par la sauvegarde ?\n\n"
                              "⚠️ Cette action est irréversible !") == QMessageBox::Yes) {

        Database::getConnection().close();

        QFile::remove(dbPath);

        QFile sourceFile(backupPath);
        if (sourceFile.copy(dbPath)) {
            Database::initialize();
            QMessageBox::information(this, "Succès", "Base restaurée avec succès.");
            qInfo() << "[SettingsView] Restore réussi depuis:" << backupPath;
        } else {
            Database::initialize();
            qWarning() << "[SettingsView] Échec restore:" << sourceFile.errorString();
            QMessageBox::critical(this, "Erreur", "Impossible de restaurer la sauvegarde.");
        }
    }
}

void SettingsView::onClearDataClicked() {
    if (QMessageBox::warning(this, "Attention ⚠️",
                             "Supprimer TOUTES les données ?\n\n"
                             "Cette action est IRREVERSIBLE !\n\n"
                             "Êtes-vous absolument sûr ?") == QMessageBox::Yes) {

        if (!Database::getConnection().transaction()) {
            qCritical() << "[SettingsView] Échec démarrage transaction clear";
            QMessageBox::critical(this, "Erreur", "Erreur système lors de la réinitialisation.");
            return;
        }

        bool success = true;
        success &= Database::executeQuery("DELETE FROM prescription_items");
        success &= Database::executeQuery("DELETE FROM prescriptions");
        success &= Database::executeQuery("DELETE FROM sale_items");
        success &= Database::executeQuery("DELETE FROM sales");
        success &= Database::executeQuery("DELETE FROM products");
        success &= Database::executeQuery("DELETE FROM suppliers");
        success &= Database::executeQuery("DELETE FROM patients");

        if (success && Database::getConnection().commit()) {
            qInfo() << "[SettingsView] Données réinitialisées avec succès";
            QMessageBox::information(this, "Succès", "Toutes les données ont été réinitialisées.");
        } else {
            qWarning() << "[SettingsView] Échec clear " << Database::getLastError();
            Database::getConnection().rollback();
            QMessageBox::critical(this, "Erreur", "Une erreur est survenue lors de la réinitialisation.");
        }
    }
}