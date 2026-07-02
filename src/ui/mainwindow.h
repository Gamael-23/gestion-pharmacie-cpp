#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QListWidget>
#include <QStackedWidget>

class MainWindow : public QMainWindow {
    Q_OBJECT  // ← TRÈS IMPORTANT !

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();  // ← Déclaré

private slots:  // ← slots (pas juste private)
    void onMenuItemClicked(QListWidgetItem *item);

private:
    void setupUI();
    void createSidebar();
    void loadPage(int pageId);

    QListWidget *sidebar;
    QStackedWidget *stackedWidget;
};

#endif // MAINWINDOW_H