#pragma once
#include <QSqlDatabase>
#include <QString>

class Database {
public:
    Database();
    ~Database();
    bool open();
    QString lastError() const;
    QSqlDatabase db() const { return db_; }

private:
    QSqlDatabase db_;
    QString error_;
};
