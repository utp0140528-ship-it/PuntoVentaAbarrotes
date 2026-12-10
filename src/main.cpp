#include "Database.h"
#include "MainWindow.h"
#include <QApplication>
#include <QMessageBox>
#include <QInputDialog>
#include <QLineEdit>
#include <QSqlQuery>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("Punto de Venta");
    QApplication::setOrganizationName("SistemaLocal");

    Database database;
    if (!database.open()) {
        QMessageBox::critical(nullptr, "Error de base de datos", database.lastError());
        return 1;
    }

    // Acceso local sencillo de administrador. PIN inicial: 1234.
    QSqlQuery q(database.db());
    q.exec("SELECT value FROM settings WHERE key='admin_pin'");
    QString pin = "1234";
    if (q.next()) pin = q.value(0).toString();

    bool ok = false;
    const QString entered = QInputDialog::getText(
        nullptr, "Acceso de administrador", "Introduce el PIN:",
        QLineEdit::Password, QString(), &ok);
    if (!ok || entered != pin) {
        QMessageBox::information(nullptr, "Acceso", "PIN incorrecto o acceso cancelado.");
        return 0;
    }

    MainWindow window(database.db());
    window.show();
    return app.exec();
}
