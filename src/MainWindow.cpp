#include "MainWindow.h"
#include <QApplication>
#include <QHeaderView>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QInputDialog>
#include <QDateTime>
#include <QSqlQuery>
#include <QSqlError>
#include <QFileDialog>
#include <QPrinter>
#include <QPrintDialog>
#include <QPainter>
#include <QTextDocument>
#include <QDoubleValidator>
#include <QMenuBar>
#include <QStatusBar>
#include <QSqlRecord>
#include <QPageSize>
#include <QDialogButtonBox>
#include <QFile>
#include <QTextStream>
#include <QDate>
#include <QScrollArea>
#include <QAbstractItemView>
#include <QRegularExpression>
#include <QRegularExpressionValidator>

static QString money(double v) { return QString("$%1").arg(v, 0, 'f', 2); }

MainWindow::MainWindow(QSqlDatabase db, QWidget *parent)
    : QMainWindow(parent), db_(db) {
    setWindowTitle("Punto de Venta - Abarrotes");
    resize(1250, 780);
    buildUi();
    refreshProducts();
    refreshDaily();
    refreshMonthly();
    refreshCash();
    for (int i=0;i<6;++i) loadPending(i);
}

void MainWindow::buildUi() {
    auto *central = new QWidget;
    auto *layout = new QVBoxLayout(central);
    auto *header = new QHBoxLayout;
    auto *title = new QLabel("PUNTO DE VENTA  |  ABARROTES");
    title->setStyleSheet("font-size:22px;font-weight:700;color:#17324d;padding:8px;");
    dashboardInfo_ = new QLabel("Administración local");
    dashboardInfo_->setStyleSheet("color:#526579;font-size:13px;");
    header->addWidget(title);
    header->addStretch();
    header->addWidget(dashboardInfo_);
    layout->addLayout(header);

    mainTabs_ = new QTabWidget;
    mainTabs_->addTab(buildSalesPage(), "Punto de venta");
    mainTabs_->addTab(buildProductsPage(), "Productos");
    mainTabs_->addTab(buildDailyPage(), "Ventas del día");
    mainTabs_->addTab(buildCashPage(), "Corte de caja");
    mainTabs_->addTab(buildMonthlyPage(), "Historial mensual");
    mainTabs_->addTab(buildSettingsPage(), "Configuración");
    layout->addWidget(mainTabs_);
    setCentralWidget(central);
    statusBar()->showMessage("Base de datos local conectada");
    setStyleSheet(
        "QMainWindow{background:#f3f6fa;} QTabWidget::pane{border:1px solid #d5dee8;background:white;}"
        "QTabBar::tab{padding:11px 18px;background:#e8eef5;border:1px solid #d5dee8;}"
        "QTabBar::tab:selected{background:white;color:#1769aa;font-weight:bold;}"
        "QPushButton{padding:8px 13px;border-radius:5px;background:#1769aa;color:white;}"
        "QPushButton:hover{background:#125487;} QLineEdit,QComboBox,QSpinBox,QDoubleSpinBox{padding:7px;border:1px solid #c8d3df;border-radius:4px;background:white;}"
        "QTableWidget{background:white;gridline-color:#e5eaf0;} QHeaderView::section{background:#eaf0f6;padding:7px;border:0;font-weight:bold;}"
    );
}

QWidget *MainWindow::buildSalesPage() {
    auto *page = new QWidget;
    auto *v = new QVBoxLayout(page);
    auto *hint = new QLabel("Hasta seis ventas independientes. Puedes cambiar de pestaña, guardar una venta pendiente y recuperarla después.");
    hint->setStyleSheet("color:#526579;padding:5px;");
    v->addWidget(hint);
    salesTabs_ = new QTabWidget;
    for (int i=0;i<6;++i) {
        auto *p = new QWidget;
        auto *l = new QVBoxLayout(p);
        auto *bar = new QHBoxLayout;
        sales_[i].page = p;
        sales_[i].search = new QLineEdit;
        sales_[i].search->setPlaceholderText("Escanea código de barras o escribe nombre del producto...");
        auto *add = new QPushButton("Agregar");
        bar->addWidget(sales_[i].search, 1);
        bar->addWidget(add);
        l->addLayout(bar);
        sales_[i].table = new QTableWidget(0,5);
        sales_[i].table->setHorizontalHeaderLabels({"ID","Producto","Cantidad","Precio","Importe"});
        sales_[i].table->horizontalHeader()->setSectionResizeMode(1,QHeaderView::Stretch);
        sales_[i].table->setSelectionBehavior(QAbstractItemView::SelectRows);
        sales_[i].table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        l->addWidget(sales_[i].table,1);
        auto *actions = new QHBoxLayout;
        auto *qty = new QPushButton("Cambiar cantidad");
        auto *remove = new QPushButton("Quitar producto");
        auto *pending = new QPushButton("Guardar pendiente");
        auto *recover = new QPushButton("Recuperar pendiente");
        auto *empty = new QPushButton("Vaciar");
        actions->addWidget(qty); actions->addWidget(remove); actions->addWidget(pending);
        actions->addWidget(recover); actions->addWidget(empty);
        l->addLayout(actions);
        auto *bottom = new QHBoxLayout;
        sales_[i].total = new QLabel("TOTAL: $0.00");
        sales_[i].total->setStyleSheet("font-size:23px;font-weight:bold;color:#17324d;");
        auto *checkout = new QPushButton("COBRAR VENTA");
        checkout->setMinimumHeight(46);
        bottom->addWidget(sales_[i].total);
        bottom->addStretch();
        bottom->addWidget(checkout);
        l->addLayout(bottom);
        salesTabs_->addTab(p, QString("Venta %1").arg(i+1));

        connect(add,&QPushButton::clicked,this,[this,i]{ addProduct(i,sales_[i].search->text().trimmed()); });
        connect(sales_[i].search,&QLineEdit::returnPressed,this,[this,i]{ addProduct(i,sales_[i].search->text().trimmed()); });
        connect(qty,&QPushButton::clicked,this,[this,i]{
            int row=sales_[i].table->currentRow(); if(row<0) return;
            bool ok=false; int n=QInputDialog::getInt(this,"Cantidad","Nueva cantidad:",sales_[i].cart[row].quantity,1,99999,1,&ok);
            if(ok){sales_[i].cart[row].quantity=n;refreshCart(i);}
        });
        connect(remove,&QPushButton::clicked,this,[this,i]{
            int row=sales_[i].table->currentRow(); if(row>=0){sales_[i].cart.removeAt(row);refreshCart(i);}
        });
        connect(pending,&QPushButton::clicked,this,[this,i]{savePending(i);});
        connect(recover,&QPushButton::clicked,this,[this,i]{loadPending(i);});
        connect(empty,&QPushButton::clicked,this,[this,i]{clearCart(i);});
        connect(checkout,&QPushButton::clicked,this,[this,i]{completeSale(i);});
    }
    v->addWidget(salesTabs_);
    return page;
}

QWidget *MainWindow::buildProductsPage() {
    auto *page=new QWidget; auto *v=new QVBoxLayout(page);
    auto *bar=new QHBoxLayout;
    auto *search=new QLineEdit; search->setPlaceholderText("Buscar por nombre o código de barras...");
    auto *add=new QPushButton("Nuevo producto");
    auto *edit=new QPushButton("Editar seleccionado");
    auto *deactivate=new QPushButton("Desactivar");
    bar->addWidget(search,1); bar->addWidget(add); bar->addWidget(edit); bar->addWidget(deactivate);
    v->addLayout(bar);
    productsTable_=new QTableWidget(0,7);
    productsTable_->setHorizontalHeaderLabels({"ID","Código","Producto","Categoría","Costo","Precio","Stock"});
    productsTable_->horizontalHeader()->setSectionResizeMode(2,QHeaderView::Stretch);
    productsTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    productsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    v->addWidget(productsTable_);
    connect(add,&QPushButton::clicked,this,[this]{showProductDialog();});
    connect(edit,&QPushButton::clicked,this,[this]{
        int r=productsTable_->currentRow(); if(r>=0) showProductDialog(productsTable_->item(r,0)->text().toInt());
    });
    connect(deactivate,&QPushButton::clicked,this,[this]{
        int r=productsTable_->currentRow(); if(r<0)return;
        int id=productsTable_->item(r,0)->text().toInt();
        if(QMessageBox::question(this,"Confirmar","¿Desactivar este producto?")==QMessageBox::Yes){
            QSqlQuery q(db_); q.prepare("UPDATE products SET active=0 WHERE id=?");q.addBindValue(id);q.exec();refreshProducts();
        }
    });
    connect(search,&QLineEdit::textChanged,this,[this](const QString &s){
        for(int r=0;r<productsTable_->rowCount();++r){
            bool match=false; for(int c=1;c<=2;++c) if(productsTable_->item(r,c)->text().contains(s,Qt::CaseInsensitive)) match=true;
            productsTable_->setRowHidden(r,!match);
        }
    });
    return page;
}

QWidget *MainWindow::buildDailyPage() {
    auto *page=new QWidget; auto *v=new QVBoxLayout(page);
    auto *bar=new QHBoxLayout; auto *refresh=new QPushButton("Actualizar"); auto *exportBtn=new QPushButton("Exportar CSV");
    auto *total=new QLabel; total->setObjectName("dailyTotal");
    bar->addWidget(total);bar->addStretch();bar->addWidget(exportBtn);bar->addWidget(refresh);v->addLayout(bar);
    dailyTable_=new QTableWidget(0,7);
    dailyTable_->setHorizontalHeaderLabels({"Folio","Fecha y hora","Subtotal","Descuento","Total","Pago","Recibido"});
    dailyTable_->horizontalHeader()->setSectionResizeMode(1,QHeaderView::Stretch);
    dailyTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    v->addWidget(dailyTable_);
    connect(refresh,&QPushButton::clicked,this,&MainWindow::refreshDaily);
    connect(exportBtn,&QPushButton::clicked,this,[this]{
        QString path=QFileDialog::getSaveFileName(this,"Guardar ventas del día","ventas_dia.csv","CSV (*.csv)");
        if(path.isEmpty())return;
        QFile f(path);if(!f.open(QIODevice::WriteOnly|QIODevice::Text))return;
        QTextStream out(&f);out<<"Folio,Fecha,Subtotal,Descuento,Total,Pago,Recibido\n";
        for(int r=0;r<dailyTable_->rowCount();++r){QStringList cells;for(int c=0;c<7;++c)cells<<dailyTable_->item(r,c)->text();out<<cells.join(",")<<"\n";}
    });
    return page;
}

QWidget *MainWindow::buildCashPage() {
    auto *page=new QWidget;auto *v=new QVBoxLayout(page);
    cashStatus_=new QLabel;cashStatus_->setStyleSheet("font-size:18px;font-weight:bold;padding:10px;");
    v->addWidget(cashStatus_);
    auto *form=new QGroupBox("Operaciones de caja");auto *grid=new QGridLayout(form);
    auto *open=new QPushButton("Abrir caja");auto *movement=new QPushButton("Entrada / retiro");auto *close=new QPushButton("Realizar corte y cerrar caja");auto *refresh=new QPushButton("Actualizar");
    grid->addWidget(open,0,0);grid->addWidget(movement,0,1);grid->addWidget(close,1,0);grid->addWidget(refresh,1,1);
    v->addWidget(form);
    auto *note=new QLabel("El efectivo esperado se calcula con fondo inicial + ventas en efectivo + entradas - retiros. Los pagos con tarjeta y transferencia no se suman al efectivo físico.");
    note->setWordWrap(true);note->setStyleSheet("color:#526579;padding:8px;");
    v->addWidget(note);v->addStretch();
    connect(open,&QPushButton::clicked,this,[this]{
        if(cashIsOpen()){showMessage("Caja","Ya existe una caja abierta.");return;}
        bool ok=false;double amount=QInputDialog::getDouble(this,"Apertura de caja","Fondo inicial:",0,0,100000000,2,&ok);
        if(!ok)return;
        QSqlQuery q(db_);q.prepare("INSERT INTO cash_sessions(opened_at,opening_cash,status) VALUES(?,?,'OPEN')");
        q.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));q.addBindValue(amount);
        if(!q.exec())showMessage("Error",q.lastError().text());refreshCash();
    });
    connect(movement,&QPushButton::clicked,this,[this]{
        int session=currentCashSession();if(!session){showMessage("Caja","Primero abre la caja.");return;}
        bool ok=false;QStringList opts={"Entrada","Retiro"};QString type=QInputDialog::getItem(this,"Movimiento","Tipo:",opts,0,false,&ok);if(!ok)return;
        double amount=QInputDialog::getDouble(this,"Movimiento","Importe:",0.01,0.01,100000000,2,&ok);if(!ok)return;
        QString note=QInputDialog::getText(this,"Movimiento","Motivo:",QLineEdit::Normal,"",&ok);if(!ok)return;
        QSqlQuery q(db_);q.prepare("INSERT INTO cash_movements(session_id,created_at,type,amount,note) VALUES(?,?,?,?,?)");
        q.addBindValue(session);q.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));q.addBindValue(type=="Entrada"?"IN":"OUT");q.addBindValue(amount);q.addBindValue(note);
        if(!q.exec())showMessage("Error",q.lastError().text());refreshCash();
    });
    connect(close,&QPushButton::clicked,this,[this]{
        int session=currentCashSession();if(!session){showMessage("Caja","No hay caja abierta.");return;}
        QSqlQuery q(db_);
        q.prepare("SELECT opening_cash FROM cash_sessions WHERE id=?");q.addBindValue(session);q.exec();q.next();
        double expected=q.value(0).toDouble();
        q.prepare("SELECT COALESCE(SUM(s.total),0) FROM sales s WHERE s.payment_method='Efectivo' AND s.created_at >= (SELECT opened_at FROM cash_sessions WHERE id=?)");q.addBindValue(session);q.exec();q.next();expected+=q.value(0).toDouble();
        q.prepare("SELECT COALESCE(SUM(CASE WHEN type='IN' THEN amount ELSE -amount END),0) FROM cash_movements WHERE session_id=?");q.addBindValue(session);q.exec();q.next();expected+=q.value(0).toDouble();
        bool ok=false;double counted=QInputDialog::getDouble(this,"Corte de caja","Efectivo contado físicamente:",expected,0,100000000,2,&ok);if(!ok)return;
        q.prepare("UPDATE cash_sessions SET closed_at=?,counted_cash=?,expected_cash=?,difference=?,status='CLOSED' WHERE id=?");
        q.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));q.addBindValue(counted);q.addBindValue(expected);q.addBindValue(counted-expected);q.addBindValue(session);
        if(q.exec())QMessageBox::information(this,"Corte realizado",QString("Efectivo esperado: %1\nEfectivo contado: %2\nDiferencia: %3").arg(money(expected),money(counted),money(counted-expected)));
        else showMessage("Error",q.lastError().text());
        refreshCash();
    });
    connect(refresh,&QPushButton::clicked,this,&MainWindow::refreshCash);
    return page;
}

QWidget *MainWindow::buildMonthlyPage() {
    auto *page=new QWidget;auto *v=new QVBoxLayout(page);
    auto *bar=new QHBoxLayout;monthlyMonth_=new QComboBox;monthlyMonth_->addItems({"Enero","Febrero","Marzo","Abril","Mayo","Junio","Julio","Agosto","Septiembre","Octubre","Noviembre","Diciembre"});
    monthlyMonth_->setCurrentIndex(QDate::currentDate().month()-1);
    monthlyYear_=new QSpinBox;monthlyYear_->setRange(2020,2100);monthlyYear_->setValue(QDate::currentDate().year());
    auto *refresh=new QPushButton("Consultar");
    bar->addWidget(new QLabel("Mes:"));bar->addWidget(monthlyMonth_);bar->addWidget(new QLabel("Año:"));bar->addWidget(monthlyYear_);bar->addWidget(refresh);bar->addStretch();v->addLayout(bar);
    monthlyTable_=new QTableWidget(0,5);monthlyTable_->setHorizontalHeaderLabels({"Folio","Fecha","Total","Método de pago","Estado"});
    monthlyTable_->horizontalHeader()->setSectionResizeMode(1,QHeaderView::Stretch);monthlyTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);v->addWidget(monthlyTable_);
    connect(refresh,&QPushButton::clicked,this,&MainWindow::refreshMonthly);
    connect(monthlyMonth_,qOverload<int>(&QComboBox::currentIndexChanged),this,[this]{refreshMonthly();});
    connect(monthlyYear_,qOverload<int>(&QSpinBox::valueChanged),this,[this]{refreshMonthly();});
    return page;
}

QWidget *MainWindow::buildSettingsPage() {
    auto *page=new QWidget;auto *v=new QVBoxLayout(page);
    auto *form=new QFormLayout;
    auto *store=new QLineEdit;auto *pin=new QLineEdit;pin->setEchoMode(QLineEdit::Password);
    QSqlQuery q(db_);q.exec("SELECT value FROM settings WHERE key='store_name'");if(q.next())store->setText(q.value(0).toString());
    form->addRow("Nombre del negocio:",store);form->addRow("Nuevo PIN administrador:",pin);
    auto *save=new QPushButton("Guardar configuración");
    v->addLayout(form);v->addWidget(save);v->addStretch();
    connect(save,&QPushButton::clicked,this,[this,store,pin]{
        QSqlQuery q(db_);q.prepare("INSERT OR REPLACE INTO settings(key,value) VALUES('store_name',?)");q.addBindValue(store->text());q.exec();
        if(!pin->text().isEmpty()){q.prepare("INSERT OR REPLACE INTO settings(key,value) VALUES('admin_pin',?)");q.addBindValue(pin->text());q.exec();}
        showMessage("Configuración","Los cambios fueron guardados. El nuevo PIN se solicitará al reiniciar.");
    });
    return page;
}

void MainWindow::showProductDialog(int id) {
    QDialog d(this);d.setWindowTitle(id?"Editar producto":"Nuevo producto");
    QFormLayout form(&d);
    QLineEdit barcode,name,category;QDoubleSpinBox cost,price;QSpinBox stock,minStock;
    cost.setMaximum(99999999);price.setMaximum(99999999);stock.setMaximum(99999999);minStock.setMaximum(99999999);
    if(id){
        QSqlQuery q(db_);q.prepare("SELECT barcode,name,category,cost,price,stock,min_stock FROM products WHERE id=?");q.addBindValue(id);q.exec();
        if(q.next()){barcode.setText(q.value(0).toString());name.setText(q.value(1).toString());category.setText(q.value(2).toString());cost.setValue(q.value(3).toDouble());price.setValue(q.value(4).toDouble());stock.setValue(q.value(5).toInt());minStock.setValue(q.value(6).toInt());}
    }
    form.addRow("Código de barras:",&barcode);form.addRow("Nombre:",&name);form.addRow("Categoría:",&category);
    form.addRow("Costo:",&cost);form.addRow("Precio de venta:",&price);form.addRow("Existencia:",&stock);form.addRow("Stock mínimo:",&minStock);
    auto *buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel);form.addRow(buttons);
    connect(buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);connect(buttons,&QDialogButtonBox::accepted,&d,&QDialog::accept);
    if(d.exec()!=QDialog::Accepted)return;
    if(name.text().trimmed().isEmpty()){showMessage("Validación","El nombre es obligatorio.");return;}
    QSqlQuery q(db_);
    if(id)q.prepare("UPDATE products SET barcode=?,name=?,category=?,cost=?,price=?,stock=?,min_stock=? WHERE id=?");
    else q.prepare("INSERT INTO products(barcode,name,category,cost,price,stock,min_stock) VALUES(?,?,?,?,?,?,?)");
    q.addBindValue(barcode.text().trimmed().isEmpty()?QVariant():QVariant(barcode.text().trimmed()));
    q.addBindValue(name.text().trimmed());q.addBindValue(category.text().trimmed());q.addBindValue(cost.value());q.addBindValue(price.value());q.addBindValue(stock.value());q.addBindValue(minStock.value());
    if(id)q.addBindValue(id);
    if(!q.exec())showMessage("Error al guardar",q.lastError().text());else refreshProducts();
}

void MainWindow::refreshProducts() {
    if(!productsTable_)return;
    productsTable_->setRowCount(0);QSqlQuery q(db_);
    q.exec("SELECT id,COALESCE(barcode,''),name,COALESCE(category,''),cost,price,stock FROM products WHERE active=1 ORDER BY name");
    while(q.next()){int r=productsTable_->rowCount();productsTable_->insertRow(r);
        for(int c=0;c<7;++c){QString s=(c==4||c==5)?money(q.value(c).toDouble()):q.value(c).toString();productsTable_->setItem(r,c,new QTableWidgetItem(s));}}
}

void MainWindow::refreshDaily() {
    if(!dailyTable_)return;dailyTable_->setRowCount(0);QSqlQuery q(db_);
    q.prepare("SELECT id,created_at,subtotal,discount,total,payment_method,received FROM sales WHERE date(created_at)=date('now','localtime') ORDER BY id DESC");q.exec();
    double total=0;
    while(q.next()){int r=dailyTable_->rowCount();dailyTable_->insertRow(r);for(int c=0;c<7;++c){QString s=(c>=2)?money(q.value(c).toDouble()):q.value(c).toString();dailyTable_->setItem(r,c,new QTableWidgetItem(s));}total+=q.value(4).toDouble();}
    auto *label=findChild<QLabel*>("dailyTotal");if(label)label->setText(QString("Total del día: %1").arg(money(total)));
}

void MainWindow::refreshMonthly() {
    if(!monthlyTable_)return;monthlyTable_->setRowCount(0);
    int m=monthlyMonth_ ? monthlyMonth_->currentIndex()+1 : QDate::currentDate().month();
    int y=monthlyYear_ ? monthlyYear_->value() : QDate::currentDate().year();
    QSqlQuery q(db_);q.prepare("SELECT id,created_at,total,payment_method,status FROM sales WHERE strftime('%m',created_at)=? AND strftime('%Y',created_at)=? ORDER BY id DESC");
    q.addBindValue(QString("%1").arg(m,2,10,QChar('0')));q.addBindValue(QString::number(y));q.exec();
    while(q.next()){int r=monthlyTable_->rowCount();monthlyTable_->insertRow(r);for(int c=0;c<5;++c){QString s=c==2?money(q.value(c).toDouble()):q.value(c).toString();monthlyTable_->setItem(r,c,new QTableWidgetItem(s));}}
}

int MainWindow::currentCashSession() const {
    QSqlQuery q(db_);q.exec("SELECT id FROM cash_sessions WHERE status='OPEN' ORDER BY id DESC LIMIT 1");return q.next()?q.value(0).toInt():0;
}
bool MainWindow::cashIsOpen() const { return currentCashSession()!=0; }

void MainWindow::refreshCash() {
    if(!cashStatus_)return;
    QSqlQuery q(db_);q.exec("SELECT id,opened_at,opening_cash FROM cash_sessions WHERE status='OPEN' ORDER BY id DESC LIMIT 1");
    if(q.next())cashStatus_->setText(QString("CAJA ABIERTA  |  Sesión #%1  |  Apertura: %2  |  Fondo inicial: %3").arg(q.value(0).toInt()).arg(q.value(1).toString(),money(q.value(2).toDouble())));
    else cashStatus_->setText("CAJA CERRADA  |  Abre caja antes de registrar cobros.");
    dashboardInfo_->setText(cashIsOpen()?"Caja abierta":"Caja cerrada");
}

void MainWindow::addProduct(int tab,const QString &term) {
    if(term.isEmpty())return;
    QSqlQuery q(db_);q.prepare("SELECT id,COALESCE(barcode,''),name,price,stock FROM products WHERE active=1 AND (barcode=? OR name LIKE ?) ORDER BY CASE WHEN barcode=? THEN 0 ELSE 1 END LIMIT 1");
    q.addBindValue(term);q.addBindValue("%"+term+"%");q.addBindValue(term);
    if(!q.exec()||!q.next()){showMessage("Producto","No se encontró el producto.");return;}
    int id=q.value(0).toInt();int stock=q.value(4).toInt();
    int idx=-1;for(int i=0;i<sales_[tab].cart.size();++i)if(sales_[tab].cart[i].productId==id)idx=i;
    if(idx>=0){if(sales_[tab].cart[idx].quantity+1>stock){showMessage("Inventario","No hay suficiente existencia.");return;}sales_[tab].cart[idx].quantity++;}
    else {if(stock<1){showMessage("Inventario","Producto sin existencia.");return;}CartLine line;line.productId=id;line.barcode=q.value(1).toString();line.name=q.value(2).toString();line.price=q.value(3).toDouble();sales_[tab].cart.push_back(line);}
    sales_[tab].search->clear();refreshCart(tab);
}

void MainWindow::refreshCart(int tab) {
    auto &s=sales_[tab];s.table->setRowCount(0);double total=0;
    for(const auto &line:s.cart){int r=s.table->rowCount();s.table->insertRow(r);
        QStringList vals={QString::number(line.productId),line.name,QString::number(line.quantity),money(line.price),money(line.quantity*line.price)};
        for(int c=0;c<vals.size();++c)s.table->setItem(r,c,new QTableWidgetItem(vals[c]));
        total+=line.quantity*line.price;
    }
    s.total->setText("TOTAL: "+money(total));
}

void MainWindow::savePending(int tab) {
    auto &s=sales_[tab];if(s.cart.isEmpty()){showMessage("Venta pendiente","No hay productos en esta venta.");return;}
    QSqlQuery q(db_);db_.transaction();
    q.prepare("INSERT INTO pending_sales(tab_no,label,updated_at) VALUES(?,?,?) ON CONFLICT(tab_no) DO UPDATE SET label=excluded.label,updated_at=excluded.updated_at");
    q.addBindValue(tab+1);q.addBindValue(QString("Venta %1").arg(tab+1));q.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));
    if(!q.exec()){db_.rollback();showMessage("Error",q.lastError().text());return;}
    q.prepare("SELECT id FROM pending_sales WHERE tab_no=?");q.addBindValue(tab+1);q.exec();q.next();int pid=q.value(0).toInt();
    q.prepare("DELETE FROM pending_items WHERE pending_id=?");q.addBindValue(pid);q.exec();
    for(const auto &line:s.cart){q.prepare("INSERT INTO pending_items(pending_id,product_id,barcode,name,quantity,unit_price) VALUES(?,?,?,?,?,?)");
        q.addBindValue(pid);q.addBindValue(line.productId);q.addBindValue(line.barcode);q.addBindValue(line.name);q.addBindValue(line.quantity);q.addBindValue(line.price);
        if(!q.exec()){db_.rollback();showMessage("Error",q.lastError().text());return;}}
    db_.commit();showMessage("Venta pendiente","La venta quedó guardada y podrá recuperarse en esta pestaña.");
}

void MainWindow::loadPending(int tab) {
    QSqlQuery q(db_);q.prepare("SELECT id FROM pending_sales WHERE tab_no=?");q.addBindValue(tab+1);q.exec();
    if(!q.next())return;int pid=q.value(0).toInt();
    QVector<CartLine> restored;
    q.prepare("SELECT product_id,COALESCE(barcode,''),name,quantity,unit_price FROM pending_items WHERE pending_id=?");q.addBindValue(pid);q.exec();
    while(q.next()){CartLine l;l.productId=q.value(0).toInt();l.barcode=q.value(1).toString();l.name=q.value(2).toString();l.quantity=q.value(3).toInt();l.price=q.value(4).toDouble();restored.push_back(l);}
    if(!restored.isEmpty()){sales_[tab].cart=restored;refreshCart(tab);}
}

void MainWindow::clearCart(int tab) {
    if(!sales_[tab].cart.isEmpty() && QMessageBox::question(this,"Vaciar venta","¿Eliminar los productos de esta venta?")!=QMessageBox::Yes)return;
    sales_[tab].cart.clear();refreshCart(tab);
}

void MainWindow::completeSale(int tab) {
    auto &s=sales_[tab];if(s.cart.isEmpty()){showMessage("Venta","Agrega productos antes de cobrar.");return;}
    if(!cashIsOpen()){showMessage("Caja","Debes abrir caja antes de cobrar.");mainTabs_->setCurrentIndex(3);return;}
    double subtotal=0;for(const auto &l:s.cart)subtotal+=l.quantity*l.price;
    bool ok=false;double discount=QInputDialog::getDouble(this,"Descuento","Descuento total ($):",0,0,subtotal,2,&ok);if(!ok)return;
    QStringList methods={"Efectivo","Tarjeta","Transferencia"};QString method=QInputDialog::getItem(this,"Forma de pago","Selecciona el método:",methods,0,false,&ok);if(!ok)return;
    double received=subtotal-discount;
    if(method=="Efectivo"){received=QInputDialog::getDouble(this,"Cobro","Efectivo recibido:",subtotal-discount,subtotal-discount,100000000,2,&ok);if(!ok)return;}
    double total=subtotal-discount;double change=method=="Efectivo"?received-total:0;
    if(method=="Efectivo" && received<total){showMessage("Cobro","El efectivo recibido no cubre el total.");return;}

    if(!db_.transaction()){showMessage("Error","No se pudo iniciar la transacción.");return;}
    QSqlQuery q(db_);
    q.prepare("INSERT INTO sales(created_at,subtotal,discount,total,payment_method,received,change_amount,status) VALUES(?,?,?,?,?,?,?,'COMPLETED')");
    q.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));q.addBindValue(subtotal);q.addBindValue(discount);q.addBindValue(total);q.addBindValue(method);q.addBindValue(received);q.addBindValue(change);
    if(!q.exec()){db_.rollback();showMessage("Error",q.lastError().text());return;}
    qint64 saleId=q.lastInsertId().toLongLong();
    for(const auto &line:s.cart){
        q.prepare("SELECT stock FROM products WHERE id=? AND active=1");q.addBindValue(line.productId);
        if(!q.exec()||!q.next()||q.value(0).toInt()<line.quantity){db_.rollback();showMessage("Inventario","Existencia insuficiente para "+line.name);return;}
        q.prepare("UPDATE products SET stock=stock-? WHERE id=?");q.addBindValue(line.quantity);q.addBindValue(line.productId);
        if(!q.exec()){db_.rollback();showMessage("Error",q.lastError().text());return;}
        q.prepare("INSERT INTO sale_items(sale_id,product_id,barcode,name,quantity,unit_price,line_total) VALUES(?,?,?,?,?,?,?)");
        q.addBindValue(saleId);q.addBindValue(line.productId);q.addBindValue(line.barcode);q.addBindValue(line.name);q.addBindValue(line.quantity);q.addBindValue(line.price);q.addBindValue(line.quantity*line.price);
        if(!q.exec()){db_.rollback();showMessage("Error",q.lastError().text());return;}
    }
    q.prepare("DELETE FROM pending_sales WHERE tab_no=?");q.addBindValue(tab+1);q.exec();
    if(!db_.commit()){db_.rollback();showMessage("Error","No se pudo confirmar la venta.");return;}
    s.cart.clear();refreshCart(tab);refreshProducts();refreshDaily();refreshMonthly();refreshCash();
    QMessageBox::StandardButton answer=QMessageBox::question(this,"Venta completada",QString("Venta #%1 registrada.\nTotal: %2\nCambio: %3\n\n¿Imprimir ticket?").arg(saleId).arg(money(total),money(change)));
    if(answer==QMessageBox::Yes)printTicket(saleId);
}

void MainWindow::printTicket(qint64 saleId) {
    QSqlQuery q(db_);q.prepare("SELECT created_at,subtotal,discount,total,payment_method,received,change_amount FROM sales WHERE id=?");q.addBindValue(saleId);q.exec();if(!q.next())return;
    QString html="<div style='font-family:monospace;width:270px;font-size:10pt;text-align:center;'>";
    QSqlQuery store(db_);store.exec("SELECT value FROM settings WHERE key='store_name'");QString storeName=store.next()?store.value(0).toString():"MI TIENDA";
    html+="<h3>"+storeName.toHtmlEscaped()+"</h3><p>Ticket de venta<br>Folio: "+QString::number(saleId)+"<br>"+q.value(0).toString()+"</p><hr>";
    QSqlQuery items(db_);items.prepare("SELECT name,quantity,unit_price,line_total FROM sale_items WHERE sale_id=?");items.addBindValue(saleId);items.exec();
    html+="<table width='100%'>";
    while(items.next())html+="<tr><td colspan='2' align='left'>"+items.value(0).toString().toHtmlEscaped()+"</td></tr><tr><td align='left'>"+QString::number(items.value(1).toInt())+" x "+money(items.value(2).toDouble())+"</td><td align='right'>"+money(items.value(3).toDouble())+"</td></tr>";
    html+="</table><hr><p align='right'>Subtotal: "+money(q.value(1).toDouble())+"<br>Descuento: "+money(q.value(2).toDouble())+"<br><b>TOTAL: "+money(q.value(3).toDouble())+"</b><br>Pago: "+q.value(4).toString()+"<br>Recibido: "+money(q.value(5).toDouble())+"<br>Cambio: "+money(q.value(6).toDouble())+"</p><hr><p>¡Gracias por su compra!</p></div>";
    QPrinter printer(QPrinter::HighResolution);printer.setPageSize(QPageSize(QSizeF(80,200),QPageSize::Millimeter));printer.setFullPage(false);
    QPrintDialog dialog(&printer,this);dialog.setWindowTitle("Imprimir ticket térmico 80 mm");if(dialog.exec()!=QDialog::Accepted)return;
    QTextDocument doc;doc.setHtml(html);doc.print(&printer);
}

void MainWindow::showMessage(const QString &title,const QString &message) {
    QMessageBox::information(this,title,message);
}
