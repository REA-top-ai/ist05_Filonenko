#include "ui/AppController.h"
#include <QDir>
#include <QLibraryInfo>
#include <QTranslator>
#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QStandardPaths>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setOrganizationName("LanguageLearning");
    app.setApplicationName("Language Learning App");
    QQuickStyle::setStyle("Basic");
    QTranslator qtRussian; // Russian buttons in the file dialogs
    if (qtRussian.load("qtbase_ru", QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        app.installTranslator(&qtRussian);
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    Database db;
    db.open(dir + "/data.sqlite"); // failures are shown in the window
    AppController backend(db);
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.load(QUrl("qrc:/qml/Main.qml"));
    return engine.rootObjects().isEmpty() ? 1 : app.exec();
}
