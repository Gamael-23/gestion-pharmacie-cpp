#include "prescriptionview.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QLabel>
#include <QDebug>
#include "prescriptiondialog.h"

PrescriptionView::PrescriptionView(QWidget *parent) : QWidget(parent) {
    setupUI();
    refreshData();
}

void PrescriptionView::setupUI() {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0,0,0,0);
    layout->setSpacing(16);

    // Header
    auto *headerLayout = new QHBoxLayout;
    // ✅ CORRECTION 1: Suppression du style inline blanc, le QSS gère la couleur
    headerLayout->addWidget(new QLabel("<b>Ordonnances</b>"));
    headerLayout->addStretch();

    statusFilter = new QComboBox;
    statusFilter->addItems({"Toutes", "En attente", "En cours", "Prête", "Terminée"});
    statusFilter->setFixedWidth(150);
    headerLayout->addWidget(statusFilter);

    btnNew = new QPushButton("+ Nouvelle ordonnance");
    headerLayout->addWidget(btnNew);
    layout->addLayout(headerLayout);

    // Main split
    auto *mainSplit = new QHBoxLayout;
    mainSplit->setSpacing(20);

    // Left: Pending list
    QWidget *pendingPanel = new QWidget;
    pendingPanel->setObjectName("panel");
    auto *pendingLayout = new QVBoxLayout(pendingPanel);
    // ✅ CORRECTION 1: Suppression du style inline blanc
    pendingLayout->addWidget(new QLabel("<b>En attente de traitement</b>"));

    pendingList = new QListWidget;
    pendingList->setStyleSheet("background:transparent; border:none;");
    pendingList = new QListWidget;
    pendingList->setStyleSheet("background:transparent; border:none;");
    // Ligne supprimée - pas nécessaire car setData(Qt::DisplayRole, html) fonctionne nativement
    pendingLayout->addWidget(pendingList);
    pendingLayout->addWidget(pendingList);
    mainSplit->addWidget(pendingPanel, 1);

    // Right: All prescriptions table
    QWidget *tablePanel = new QWidget;
    tablePanel->setObjectName("panel");
    auto *tableLayout = new QVBoxLayout(tablePanel);
    // ✅ CORRECTION 1: Suppression du style inline blanc
    tableLayout->addWidget(new QLabel("<b>Historique des ordonnances</b>"));

    tableView = new QTableWidget(0, 6);
    tableView->setHorizontalHeaderLabels({"ID", "Patient", "Médecin", "Date", "Statut", "Priorité"});
    tableView->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    tableView->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    tableView->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    tableView->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    tableView->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    tableView->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    tableView->setShowGrid(false);
    tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableLayout->addWidget(tableView);

    btnProcess = new QPushButton("Traiter");
    btnProcess->setObjectName("primaryBtn");
    btnDelete = new QPushButton("Supprimer");
    btnDelete->setObjectName("danger");

    auto *btnLayout = new QHBoxLayout;
    btnLayout->addStretch();
    btnLayout->addWidget(btnProcess);
    btnLayout->addWidget(btnDelete);
    tableLayout->addLayout(btnLayout);

    mainSplit->addWidget(tablePanel, 2);
    layout->addLayout(mainSplit);

    // Connections
    connect(btnNew, &QPushButton::clicked, this, &PrescriptionView::onNewPrescription);
    connect(statusFilter, QOverload<const QString &>::of(&QComboBox::currentTextChanged),
            this, &PrescriptionView::onStatusChanged);
    connect(btnProcess, &QPushButton::clicked, this, &PrescriptionView::onProcessPrescription);
    connect(btnDelete, &QPushButton::clicked, this, &PrescriptionView::onDeletePrescription);
}

void PrescriptionView::populateTable(const QVector<Prescription> &prescriptions) {
    tableView->setRowCount(prescriptions.size());
    for (int i = 0; i < prescriptions.size(); ++i) {
        const auto &p = prescriptions[i];
        tableView->setItem(i, 0, new QTableWidgetItem(QString::number(p.id)));
        tableView->setItem(i, 1, new QTableWidgetItem(p.patientName.isEmpty() ? "Patient inconnu" : p.patientName));
        tableView->setItem(i, 2, new QTableWidgetItem(p.doctorName));
        tableView->setItem(i, 3, new QTableWidgetItem(p.dateCreated.toString("dd/MM/yyyy")));

        // Status badge
        QString statusText, statusClass;
        if (p.status == "pending") { statusText = "En attente"; statusClass = "critique"; }
        else if (p.status == "in_progress") { statusText = "En cours"; statusClass = "faible"; }
        else if (p.status == "ready") { statusText = "Prête"; statusClass = "ok"; }
        else { statusText = "Terminée"; statusClass = "ok"; }

        QLabel *badge = new QLabel(statusText);
        badge->setObjectName("badge");
        badge->setProperty(statusClass.toUtf8(), true);
        badge->setAlignment(Qt::AlignCenter);
        tableView->setCellWidget(i, 4, badge);

        // Priority
        QLabel *prioBadge = new QLabel(p.priority == "urgent" ? "🔴 Urgent" : "🔵 Normal");
        prioBadge->setAlignment(Qt::AlignCenter);
        tableView->setCellWidget(i, 5, prioBadge);
    }
}

void PrescriptionView::populatePendingList(const QVector<Prescription> &prescriptions) {
    pendingList->clear();
    for (const auto &p : prescriptions) {
        if (p.status == "pending") {
            QString urgencyClass = p.priority == "urgent" ? "border-left: 3px solid #ef4444;" : "border-left: 3px solid #f59e0b;";
            QString urgencyText = p.priority == "urgent" ? "<span style='float:right; color:#f87171;'>Urgent</span>" :
                                      "<span style='float:right; color:#fbbf24;'>Normal</span>";
            QString html = QString("<div style='background:#f1f5f9; padding:10px; border-radius:8px; %1'>"
                                   "<b>Ord. #%2</b> · %3<br>Patient: %4 %5</div>")
                               .arg(urgencyClass).arg(p.id).arg(p.doctorName).arg(p.patientName).arg(urgencyText);

            QListWidgetItem *item = new QListWidgetItem;
            // ✅ CORRECTION 2: Utiliser setData pour que Qt interprète le HTML
            item->setData(Qt::DisplayRole, html);
            item->setData(Qt::UserRole, p.id);
            item->setSizeHint(QSize(0, 70));
            pendingList->addItem(item);
        }
    }
}

void PrescriptionView::refreshData() {
    auto all = PrescriptionDAO::getAll();
    populateTable(all);
    populatePendingList(all);
}

int PrescriptionView::getSelectedId() const {
    auto idx = tableView->selectionModel()->selectedRows();
    return idx.isEmpty() ? -1 : tableView->item(idx.first().row(), 0)->text().toInt();
}

void PrescriptionView::onStatusChanged(const QString &status) {
    if (status == "Toutes") {
        populateTable(PrescriptionDAO::getAll());
    } else {
        QString dbStatus;
        if (status == "En attente") dbStatus = "pending";
        else if (status == "En cours") dbStatus = "in_progress";
        else if (status == "Prête") dbStatus = "ready";
        else dbStatus = "completed";
        populateTable(PrescriptionDAO::getByStatus(dbStatus));
    }
}

void PrescriptionView::onProcessPrescription() {
    int id = getSelectedId();
    if (id == -1) {
        QMessageBox::warning(this, "Info", "Sélectionnez une ordonnance à traiter.");
        return;
    }

    Prescription p = PrescriptionDAO::getById(id);
    QString newStatus, successMsg;

    if (p.status == "pending") {
        newStatus = "in_progress";
        successMsg = "Ordonnance passée en cours de traitement";
    } else if (p.status == "in_progress") {
        newStatus = "ready";
        successMsg = "Ordonnance prête à être délivrée";
    } else if (p.status == "ready") {
        newStatus = "completed";
        successMsg = "Ordonnance marquée comme terminée";
    } else {
        QMessageBox::information(this, "Info", "Cette ordonnance est déjà terminée.");
        return;
    }

    if (PrescriptionDAO::updateStatus(id, newStatus)) {
        qInfo() << "[PrescriptionView] Ordonnance #" << id << " passée de" << p.status << "à" << newStatus;
        QMessageBox::information(this, "Succès", successMsg);
        refreshData();
    } else {
        qWarning() << "[PrescriptionView] Échec updateStatus pour ordonnance #" << id;
        QMessageBox::critical(this, "Erreur", "Impossible de mettre à jour le statut.");
    }
}

void PrescriptionView::onDeletePrescription() {
    int id = getSelectedId();
    if (id == -1) {
        QMessageBox::warning(this, "Info", "Sélectionnez une ordonnance à supprimer.");
        return;
    }
    if (QMessageBox::question(this, "Confirmation", "Supprimer cette ordonnance ?") == QMessageBox::Yes) {
        if (PrescriptionDAO::remove(id)) {
            qInfo() << "[PrescriptionView] Ordonnance #" << id << " supprimée";
            refreshData();
        } else {
            qWarning() << "[PrescriptionView] Échec suppression ordonnance #" << id;
            QMessageBox::critical(this, "Erreur", "Impossible de supprimer l'ordonnance.");
        }
    }
}

void PrescriptionView::onNewPrescription() {
    PrescriptionDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        refreshData();
    }
}