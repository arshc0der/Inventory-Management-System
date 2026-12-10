#include "mainwindow.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>

int main(int argc, char *argv[])
{
    // Used by requestAdminPermission(): getting this far means permission was granted.
    if (argc == 2 && qstrcmp(argv[1], "--admin-check") == 0)
        return 0;

    QApplication app(argc, argv);
    QApplication::setOrganizationName("IMS");
    QApplication::setApplicationName("IMS Recovery");
    QApplication::setStyle("Fusion");
    QApplication::setWindowIcon(QIcon(":/logo.png"));

    QCommandLineParser parser;
    parser.setApplicationDescription("IMS last-resort account recovery");
    parser.addHelpOption();
    QCommandLineOption db("db", "Path to i_m_s.db", "path");
    parser.addOption(db);
    parser.process(app);

    MainWindow window(parser.value(db));
    window.show();
    return app.exec();
}
