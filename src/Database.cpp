#include "Database.h"
#include <QDir>
#include <QCoreApplication>
#include <QSqlQuery>
#include <QSqlError>

Database::Database() {
    const QString dir = QCoreApplication::applicationDirPath() + "/data";
    QDir().mkpath(dir);
    db_ = QSqlDatabase::addDatabase("QSQLITE");
    db_.setDatabaseName(dir + "/punto_venta.db");
}

Database::~Database() {
    if (db_.isOpen()) db_.close();
}

QString Database::lastError() const { return error_; }

bool Database::open() {
    if (!db_.open()) {
        error_ = db_.lastError().text();
        return false;
    }

    QSqlQuery q(db_);
    const QStringList schema = {
        "PRAGMA foreign_keys = ON",
        "CREATE TABLE IF NOT EXISTS products ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, barcode TEXT UNIQUE, name TEXT NOT NULL,"
        "category TEXT, cost REAL NOT NULL DEFAULT 0, price REAL NOT NULL DEFAULT 0,"
        "stock INTEGER NOT NULL DEFAULT 0, min_stock INTEGER NOT NULL DEFAULT 0,"
        "active INTEGER NOT NULL DEFAULT 1)",
        "CREATE TABLE IF NOT EXISTS sales ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, created_at TEXT NOT NULL,"
        "subtotal REAL NOT NULL, discount REAL NOT NULL DEFAULT 0, total REAL NOT NULL,"
        "payment_method TEXT NOT NULL, received REAL NOT NULL DEFAULT 0,"
        "change_amount REAL NOT NULL DEFAULT 0, status TEXT NOT NULL DEFAULT 'COMPLETED')",
        "CREATE TABLE IF NOT EXISTS sale_items ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, sale_id INTEGER NOT NULL,"
        "product_id INTEGER, barcode TEXT, name TEXT NOT NULL, quantity INTEGER NOT NULL,"
        "unit_price REAL NOT NULL, line_total REAL NOT NULL,"
        "FOREIGN KEY(sale_id) REFERENCES sales(id),"
        "FOREIGN KEY(product_id) REFERENCES products(id) ON DELETE SET NULL)",
        "CREATE TABLE IF NOT EXISTS pending_sales ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, tab_no INTEGER NOT NULL UNIQUE,"
        "label TEXT NOT NULL DEFAULT '', updated_at TEXT NOT NULL)",
        "CREATE TABLE IF NOT EXISTS pending_items ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, pending_id INTEGER NOT NULL,"
        "product_id INTEGER, barcode TEXT, name TEXT NOT NULL, quantity INTEGER NOT NULL,"
        "unit_price REAL NOT NULL, FOREIGN KEY(pending_id) REFERENCES pending_sales(id) ON DELETE CASCADE)",
        "CREATE TABLE IF NOT EXISTS cash_sessions ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, opened_at TEXT NOT NULL,"
        "opening_cash REAL NOT NULL, closed_at TEXT, counted_cash REAL,"
        "expected_cash REAL, difference REAL, status TEXT NOT NULL DEFAULT 'OPEN')",
        "CREATE TABLE IF NOT EXISTS cash_movements ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, session_id INTEGER NOT NULL,"
        "created_at TEXT NOT NULL, type TEXT NOT NULL, amount REAL NOT NULL, note TEXT,"
        "FOREIGN KEY(session_id) REFERENCES cash_sessions(id))",
        "CREATE TABLE IF NOT EXISTS settings (key TEXT PRIMARY KEY, value TEXT NOT NULL)"
    };
    for (const QString &sql : schema) {
        if (!q.exec(sql)) {
            error_ = q.lastError().text();
            return false;
        }
    }
    q.exec("INSERT OR IGNORE INTO settings(key,value) VALUES('store_name','MI TIENDA')");
    q.exec("INSERT OR IGNORE INTO settings(key,value) VALUES('admin_pin','1234')");
    return true;
}
