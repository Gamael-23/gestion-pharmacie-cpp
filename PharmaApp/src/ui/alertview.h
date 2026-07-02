#ifndef ALERTVIEW_H
#define ALERTVIEW_H

#include <QWidget>
#include <QTableWidget>
#include <QLabel>

class AlertView : public QWidget {
    Q_OBJECT
public:
    explicit AlertView(QWidget *parent = nullptr);
    void refreshData();

private:
    void setupUI();
    QTableWidget *tableAlerts;
};

#endif // ALERTVIEW_H