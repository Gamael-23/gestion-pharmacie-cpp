#include "ticketprinter.h"
#include <QPrinter>
#include <QPrintPreviewDialog>
#include <QTextDocument>
#include <QDateTime>

bool TicketPrinter::printTicket(const QVector<SaleItem> &items, double total) {
    QString html;
    html += "<div style='font-family: monospace; width: 300px; margin: auto; font-size: 12px;'>";
    html += "<h3 style='text-align:center;'>PHARMACIE CENTRALE</h3>";
    html += "<p style='text-align:center;font-size:10px;'>123 Rue de la Santé<br>75000 Paris</p><hr>";
    html += "<p>Ticket #" + QString::number(QDateTime::currentMSecsSinceEpoch() % 10000) + "<br>";
    html += QDateTime::currentDateTime().toString("dd/MM/yyyy hh:mm") + "</p><hr>";

    for (const auto &item : items) {
        html += QString("<div style='display:flex;justify-content:space-between;'><span>%1 x %2</span><span>%3 €</span></div>")
                    .arg(item.quantity).arg(item.productName).arg(item.totalLine, 0, 'f', 2);
    }
    html += "<hr><h3 style='text-align:right;'>TOTAL: " + QString::number(total, 'f', 2) + " €</h3>";
    html += "<p style='text-align:center;font-size:10px;'>Merci de votre visite !</p></div>";

    QPrinter printer;
    printer.setPageSize(QPageSize(QPageSize::A7));
    QPrintPreviewDialog preview(&printer);
    preview.setWindowTitle("Aperçu Ticket");
    QObject::connect(&preview, &QPrintPreviewDialog::paintRequested, [&html](QPrinter *p) {
        QTextDocument doc; doc.setHtml(html); doc.print(p);
    });
    return preview.exec() == QDialog::Accepted;
}