#include "mainwindow.h"
#include "core/session.h"
#include "data/userdao.h"

#include "dashboardview.h"
#include "patientview.h"
#include "prescriptionview.h"
#include "stockmedicineview.h"
#include "stockmarketview.h"
#include "saleview.h"
#include "supplierview.h"
#include "reportview.h"
#include "settingsview.h"

#include <QHBoxLayout>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QDebug>
#include <QLabel>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setupUI();
    loadPage(2);
}

MainWindow::~MainWindow() {}

void MainWindow::setupUI() {
    setWindowTitle("PharmaMarket Pro");
    setMinimumSize(1100, 700);

    auto *centralWidget = new QWidget(this);
    auto *mainLayout = new QHBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    sidebar = new QListWidget;
    sidebar->setFixedWidth(240);
    sidebar->setObjectName("sidebar");
    connect(sidebar, &QListWidget::itemClicked, this, &MainWindow::onMenuItemClicked);
    mainLayout->addWidget(sidebar);

    stackedWidget = new QStackedWidget;
    stackedWidget->setObjectName("mainStack");
    mainLayout->addWidget(stackedWidget);

    setCentralWidget(centralWidget);
    createSidebar();
}

void MainWindow::createSidebar() {
    sidebar->clear();
    bool isAdmin = Session::instance().isAdmin();

    auto addHeader = [this](const QString &text) {
        auto *item = new QListWidgetItem(text);
        item->setFlags(item->flags() & ~Qt::ItemIsEnabled & ~Qt::ItemIsSelectable);
        item->setForeground(QColor("#7f8c8d"));
        item->setData(Qt::UserRole, -1);
        sidebar->addItem(item);
    };

    auto addItem = [this](const QString &text, int pageId) {
        auto *item = new QListWidgetItem(text);
        item->setData(Qt::UserRole, pageId);
        sidebar->addItem(item);
    };

    addHeader("📊 PRINCIPAL");
    addItem("🏠 Tableau de Bord", 2);

    addHeader("💊 PHARMACIE");
    addItem("👥 Patients", 3);
    addItem("📋 Ordonnances", 4);
    addItem("📦 Stock Médicaments", 6);
    addItem("💊 Caisse Pharmacie", 10);

    addHeader("🛍️ MARKET");
    addItem("📦 Stock Market", 15);
    addItem("🛒 Caisse Market", 16);

    if (isAdmin) {
        addHeader(" GESTION & ADMIN");
        addItem("🏢 Fournisseurs", 8);
        addItem("📊 Rapports", 11);
        addItem("⚙️ Paramètres", 12);
    }
}

void MainWindow::onMenuItemClicked(QListWidgetItem *item) {
    int pageId = item->data(Qt::UserRole).toInt();
    if (pageId != -1) loadPage(pageId);
}

void MainWindow::loadPage(int pageId) {
    if (stackedWidget->count() > 0 && stackedWidget->currentWidget()->property("pageId").toInt() == pageId) return;

    QWidget *page = nullptr;
    switch (pageId) {
    case 2:  page = new DashboardView(); break;
    case 3:  page = new PatientView(); break;
    case 4:  page = new PrescriptionView(); break;
    case 6:  page = new StockMedicineView(); break;
    case 10: page = new SaleView(TypeMedicine); break;
    case 15: page = new StockMarketView(); break;
    case 16: page = new SaleView(TypeMarket); break;
    case 8:  page = new SupplierView(); break;
    case 11: page = new ReportView(); break;
    case 12: page = new SettingsView(); break;
    default: page = new QLabel("<h2>Module en construction</h2>");
    }

    if (page) {
        page->setProperty("pageId", pageId);
        while (stackedWidget->count() > 0) delete stackedWidget->widget(0);
        stackedWidget->addWidget(page);
        stackedWidget->setCurrentWidget(page);
    }
}