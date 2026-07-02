#ifndef SETTINGSVIEW_H
#define SETTINGSVIEW_H

#include <QWidget>
#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>

class SettingsView : public QWidget {
    Q_OBJECT
public:
    explicit SettingsView(QWidget *parent = nullptr);

private slots:
    void onBackupClicked();
    void onRestoreClicked();
    void onClearDataClicked();

private:
    void setupUI();
};

#endif // SETTINGSVIEW_H