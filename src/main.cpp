#include "mainwindow.h"
#include "loadingscreen.h"
#include "config.h"
#include "log.h"

#include <QApplication>
#include <QDir>
#include <QLocale>
#include <QRegularExpression>
#include <QTranslator>

int main(int argc, char *argv[])
{
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::Round);
    QCoreApplication::setAttribute(Qt::AA_UseStyleSheetPropagationInWidgetStyles, true);

    QApplication a(argc, argv);
    a.setStyle("fusion");

    QCoreApplication::setOrganizationName("pret");
    QCoreApplication::setApplicationName("porymap");
    QCoreApplication::setApplicationVersion(PORYMAP_VERSION);
    logInit();
    porymapConfig.load();

    QTranslator translator;
    QString language = porymapConfig.language;
    if (language == "system")
        language = QLocale().name();
    static const QRegularExpression localeRegex("^[a-z]{2}_[A-Z]{2}$");
    if (localeRegex.match(language).hasMatch()) {
        const QString translationsPath = QCoreApplication::applicationDirPath() + "/translations";
        const QString fileName = language + ".qm";
        const QStringList files = QDir(translationsPath).entryList({QStringLiteral("*.qm")}, QDir::Files);
        if (files.contains(fileName) && translator.load(translationsPath + "/" + fileName))
            QCoreApplication::installTranslator(&translator);
    }

    porysplash = new PorymapLoadingScreen;

    QObject::connect(&a, &QCoreApplication::aboutToQuit, [=]() { delete porysplash; });

    MainWindow w(nullptr);
    w.initialize();

    return a.exec();
}
