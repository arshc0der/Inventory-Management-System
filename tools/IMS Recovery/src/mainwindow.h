#pragma once
#include "recoverydb.h"

#include <QDateTime>
#include <QMainWindow>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QTableWidget;

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(const QString &initialPath);

private:
    QWidget *buildStartPage(const QString &initialPath);
    QWidget *buildWorkspace();
    QWidget *buildOverviewPage();
    QWidget *buildAdminPage();
    QWidget *buildEmployeePage();
    QWidget *buildRecoveryPage();
    QWidget *buildBackupPage();
    QWidget *buildLogPage();

    QPushButton *makeThemeButton();
    void toggleTheme();
    void openDatabase();
    void closeDatabase();
    void refresh();
    void filterEmployees();
    bool report(const QString &error, const QString &success);
    bool confirm(const QString &question);
    bool verifyOwner(const QString &purpose);
    bool requireAdmin(const QString &purpose);
    bool acceptRecordingNotice();
    bool currentAdmin(Account *out) const;
    bool selectedRow(QTableWidget *table, const QList<Account> &list, Account *out);
    void showTemporaryPassword(const QString &name, const QString &password);

    RecoveryDb m_db;
    bool m_dark = false;
    QDateTime m_verifiedUntil;
    int m_failedChecks = 0;
    QList<Account> m_all, m_admins, m_employees;
    QList<QPushButton *> m_themeButtons;

    QStackedWidget *m_root = nullptr;
    QStackedWidget *m_pages = nullptr;
    QComboBox *m_pathBox = nullptr;
    QLineEdit *m_phrase = nullptr;
    QPushButton *m_continue = nullptr;
    QLabel *m_dbChip = nullptr;
    QTableWidget *m_overview = nullptr;
    QTableWidget *m_empTable = nullptr;
    QTableWidget *m_logTable = nullptr;
    QTableWidget *m_actionTable = nullptr;
    QLineEdit *m_empSearch = nullptr;
    QComboBox *m_adminBox = nullptr;
    QLabel *m_adminDetails = nullptr;
    QLineEdit *m_pass1 = nullptr, *m_pass2 = nullptr;
    QLineEdit *m_pin = nullptr;
    QLineEdit *m_username = nullptr, *m_email = nullptr;
};
