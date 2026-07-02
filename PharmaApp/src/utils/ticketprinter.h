#ifndef TICKETPRINTER_H
#define TICKETPRINTER_H

#include <QVector>
#include <QString>
#include "data/saledao.h"

class TicketPrinter {
public:
    static bool printTicket(const QVector<SaleItem> &items, double total);
};

#endif // TICKETPRINTER_H