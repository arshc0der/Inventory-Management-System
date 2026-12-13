#include "mainwindow.h"
#include "DatabaseManager.h"  // Singleton database connection
#include "DatabaseSchema.h"    // Database schema management
#include "ims_theme.h"         // design system (themes, animations)
#include "ims_migrate.h"       // keeps older databases up to date

#include <QApplication>
#include <QMessageBox>
#include <QSqlDatabase>
#include <QDebug>

#include <QStandardPaths>
#include <QDir>
#include <QDebug>

#include <QSplashScreen>
#include <QThread>
#include <QPixmap>
#include <QIcon>
#include <QEventLoop>
#include <QTimer>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // Enterprise look & feel: Carbon-style theme, fonts, animations
    ThemeManager::instance().install();

    // Create and show the splash screen
    // vector splash (falls back to the old PNG if the SVG plugin is missing)
    QPixmap pixmap = QIcon(":/resources/splash_screen_images/splash.svg").pixmap(QSize(720, 420));
    if (pixmap.isNull())
        pixmap = QPixmap(":/resources/splash_screen_images/splash_image.png");

    // Scale the image to a smaller size (for example, 50% of its original size)
    QSize newSize(pixmap.width(), pixmap.height());  // Resize to 50% of original size
    QPixmap scaledPixmap = pixmap.scaled(newSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    QSplashScreen *splash = new QSplashScreen(scaledPixmap);
    splash->setWindowFlags(Qt::SplashScreen | Qt::WindowStaysOnTopHint);
    splash->show();

    splash->showMessage("Preparing System...", Qt::AlignBottom | Qt::AlignRight, Qt::white);
    //Create a IMS Folder
    QString appDataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);

    // Get the parent directory (e.g., AppData/Roaming)
    QDir dir(appDataPath);
    dir.cdUp(); // Go up from /Roaming/YourAppName to /Roaming

    QString imsPath = dir.absolutePath() + "/IMS";
    QDir imsDir(imsPath);

    if (!imsDir.exists()) {
        if (imsDir.mkpath(".")) {
            qDebug() << "IMS folder created at:" << imsPath;
        } else {
            qDebug() << "Failed to create IMS folder!";
        }
    } else {
        qDebug() << "IMS folder already exists at:" << imsPath;
    }

    splash->showMessage("Preparing Database...", Qt::AlignBottom | Qt::AlignRight, Qt::white);
    // Initialize the database connection
    DatabaseManager &dbManager = DatabaseManager::instance();
    if (!dbManager.getDatabase().isOpen()) {
        QMessageBox::critical(nullptr, "Database Error", "Failed to connect to the database!");
        splash->close();  // Close splash screen before exiting
        return 1;  // Exit the application
    }

    // Initialize database schema (create tables if needed)
    DatabaseSchema::initializeDatabase();

    // Older installations lack the tables added by newer versions: check and create what is missing.
    splash->showMessage("Updating database...", Qt::AlignBottom | Qt::AlignRight, Qt::white);
    Migrate::run(true);

    // Check if the 'users' table exists (optional validation)
    QSqlQuery query;
    if (!query.exec("SELECT name FROM sqlite_master WHERE type='table' AND name='users';")) {
        qDebug() << "Error checking for table existence:" << query.lastError().text();
        splash->close();  // Close splash screen before exiting
        return 1;
    }
    query.next();
    if (query.size() == 0) {
        qDebug() << "'users' table does not exist!";
        splash->close();  // Close splash screen before exiting
        return 1;
    }

    // Short splash delay that keeps the event loop (and animations) alive,
    // instead of freezing the UI thread with QThread::sleep().
    QEventLoop splashWait;
    QTimer::singleShot(900, &splashWait, &QEventLoop::quit);
    splashWait.exec();
    // Now that everything is ready, close the splash screen
    splash->close();

    // Show the main window
    MainWindow w;
    w.show();

    return a.exec();
}
