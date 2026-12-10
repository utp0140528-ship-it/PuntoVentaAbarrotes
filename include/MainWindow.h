#pragma once
#include <QMainWindow>
#include <QSqlDatabase>
#include <QVector>
#include <QTabWidget>
#include <QTableWidget>
#include <QLineEdit>
#include <QLabel>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QPushButton>
#include <QDateEdit>
#include <QTextEdit>
#include <QPrinter>

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QSqlDatabase db, QWidget *parent = nullptr);

private:
    struct CartLine {
        int productId = 0;
        QString barcode, name;
        int quantity = 1;
        double price = 0;
    };
    struct SaleTab {
        QWidget *page = nullptr;
        QLineEdit *search = nullptr;
        QTableWidget *table = nullptr;
        QLabel *total = nullptr;
        QVector<CartLine> cart;
    };

    QSqlDatabase db_;
    QTabWidget *mainTabs_ = nullptr;
    QTabWidget *salesTabs_ = nullptr;
    SaleTab sales_[6];

    QTableWidget *productsTable_ = nullptr;
    QTableWidget *dailyTable_ = nullptr;
    QTableWidget *monthlyTable_ = nullptr;
    QComboBox *monthlyMonth_ = nullptr;
    QSpinBox *monthlyYear_ = nullptr;
    QLabel *cashStatus_ = nullptr;
    QLabel *dashboardInfo_ = nullptr;

    void buildUi();
    QWidget *buildSalesPage();
    QWidget *buildProductsPage();
    QWidget *buildDailyPage();
    QWidget *buildCashPage();
    QWidget *buildMonthlyPage();
    QWidget *buildSettingsPage();

    void refreshProducts();
    void refreshDaily();
    void refreshMonthly();
    void refreshCash();
    void refreshCart(int tab);
    void addProduct(int tab, const QString &term);
    void completeSale(int tab);
    void savePending(int tab);
    void loadPending(int tab);
    void clearCart(int tab);
    int currentCashSession() const;
    bool cashIsOpen() const;
    void printTicket(qint64 saleId);
    void showProductDialog(int id = 0);
    void showMessage(const QString &title, const QString &message);
};
