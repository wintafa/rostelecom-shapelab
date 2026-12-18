#include "mainwindow.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QStandardPaths>
#include <QDir>
#include <QFileInfo>
#include <QMessageBox>
#include <QTimer>
#include <QPixmap>
#include <cstdio>

int main(int argc,char **argv) {
    QApplication app(argc,argv); app.setApplicationName("ShapeLab"); app.setOrganizationName("ShapeLab"); app.setApplicationVersion("1.0");
    app.setStyle("Fusion"); QPalette palette; palette.setColor(QPalette::Window,Qt::white); palette.setColor(QPalette::WindowText,QColor("#172b4d"));
    palette.setColor(QPalette::Base,Qt::white); palette.setColor(QPalette::AlternateBase,QColor("#f7f9fc")); palette.setColor(QPalette::Text,QColor("#172b4d"));
    palette.setColor(QPalette::Button,QColor("#f0f3f8")); palette.setColor(QPalette::ButtonText,QColor("#172b4d")); palette.setColor(QPalette::Highlight,QColor("#dae7ff")); palette.setColor(QPalette::HighlightedText,QColor("#172b4d")); app.setPalette(palette);
    QCommandLineParser parser; parser.setApplicationDescription(QStringLiteral("Редактор фигур и связей (C++ / Qt / SQLite)")); parser.addHelpOption(); parser.addVersionOption();
    parser.addOption({"database",QStringLiteral("Путь к SQLite (по умолчанию каталог данных приложения)"),"path"});
    parser.addOption({"demo",QStringLiteral("Заполнить пустую базу демонстрационными фигурами")});
    parser.addOption({"screenshot",QStringLiteral("Сохранить снимок окна и завершить работу"),"path"}); parser.process(app);
    try {
        auto path=parser.value("database");
        if(path.isEmpty())path=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)+"/shapes.sqlite";
        if(!QDir().mkpath(QFileInfo(path).absolutePath()))throw std::runtime_error("Cannot create database directory");
        Database database(path); MainWindow window(database); window.show();
        if(parser.isSet("demo"))QTimer::singleShot(100,&window,&MainWindow::seedDemo);
        if(parser.isSet("screenshot"))QTimer::singleShot(700,&window,[&]{
            bool ok=window.grab().save(parser.value("screenshot")); if(!ok)std::fprintf(stderr,"Failed to save screenshot\n"); app.exit(ok?0:1);
        });
        return app.exec();
    } catch(const std::exception &e) { QMessageBox::critical(nullptr,QStringLiteral("Ошибка запуска"),QString::fromUtf8(e.what())); return 1; }
}
