#ifndef IMS_RECOVERY_H
#define IMS_RECOVERY_H

#include <QDialog>
#include <QList>
#include <QString>
#include <QStringList>

class QStackedWidget;
class QLineEdit;
class QComboBox;
class QLabel;
class QCheckBox;
class QTableWidget;

/*
 * Account recovery
 *   - Recovery key: a one-time key shown once when the administrator creates it. Only its salted hash is stored.
 *   - Security questions: three questions whose answers are stored as salted hashes.
 *   - Recovery dialog (login screen): prove identity with the key or the answers, see the username and email
 *     (forgot username / email), set a new password and PIN, unlock the account.
 *   - Recovery centre (administrator): reset employee passwords, unlock accounts, look up login emails.
 * Everything here works without being signed in. Five wrong attempts lock recovery for 15 minutes.
 */
namespace Recovery {

struct AdminInfo {
    int id = -1;
    QString username, email, name;
};

void ensureTables();
int currentAdminId();                       // users.id of the signed-in administrator, or -1
QList<AdminInfo> admins();
AdminInfo adminInfo(int id);
QString maskUsername(const QString &s);
QString maskEmail(const QString &s);

// recovery key
QString generateKey(int userId);            // replaces any older key; returns the formatted key
bool hasKey(int userId, QString *createdAt = nullptr);
int adminForKey(const QString &key);        // users.id the key belongs to, or -1

// security questions
QStringList presetQuestions();
bool saveQuestions(int userId, const QStringList &questions, const QStringList &answers);
QStringList questions(int userId);
bool verifyAnswers(int userId, const QStringList &answers);

// brute-force protection
bool throttled(int *secondsLeft = nullptr);
void recordFailure();
void clearFailures();

// changes
bool setAdminPassword(int userId, const QString &password);
bool setAdminPin(int userId, int pin);
bool unlockAdmin(int userId);
QString resetEmployeePassword(int employeeId, bool *ok = nullptr);   // returns the temporary password
bool unlockEmployee(int employeeId);
void audit(int userId, const QString &action, const QString &details);

// UI helpers
void showKeyDialog(QWidget *parent, const QString &key);
void runKeyWizard(QWidget *parent, int userId);
void runQuestionsWizard(QWidget *parent, int userId);
bool setupComplete(int userId);             // recovery key AND security questions both set
void promptSetupIfNeeded(QWidget *parent);  // on every administrator sign-in until both are set
void onboardNewAdmin(QWidget *parent, int userId);   // right after a company is registered
void verifyOwnKey(QWidget *parent);         // "does my stored key work?" check

} // namespace Recovery

// ---------------------------------------------------------------------------
class RecoveryDialog : public QDialog
{
    Q_OBJECT
public:
    explicit RecoveryDialog(QWidget *parent = nullptr);

private:
    enum Page { Choose, KeyPage, QuestionsPage, EmployeePage, NoMethodPage, ResetPage };
    QWidget *buildChoose();
    QWidget *buildKey();
    QWidget *buildQuestions();
    QWidget *buildInfo(const QString &title, const QString &text);
    QWidget *buildReset();
    void verifyKey();
    void loadQuestions();
    void verifyAnswers();
    void showReset(int userId);
    void applyReset();
    bool checkThrottle(QLabel *status);

    QStackedWidget *m_pages = nullptr;
    QLineEdit *m_key = nullptr;
    QLabel *m_keyStatus = nullptr;
    QComboBox *m_adminPick = nullptr;
    QList<QLineEdit *> m_answers;
    QList<QLabel *> m_questionLabels;
    QLabel *m_qStatus = nullptr;
    QLabel *m_qHint = nullptr;
    QLabel *m_who = nullptr;
    QLabel *m_userLabel = nullptr, *m_emailLabel = nullptr;
    QLineEdit *m_pw1 = nullptr, *m_pw2 = nullptr, *m_pin = nullptr;
    QCheckBox *m_unlock = nullptr;
    QLabel *m_resetStatus = nullptr;
    int m_userId = -1;
};

// ---------------------------------------------------------------------------
class RecoveryCenterDialog : public QDialog
{
    Q_OBJECT
public:
    explicit RecoveryCenterDialog(QWidget *parent = nullptr);

private:
    void reload();
    int selectedEmployee() const;

    QTableWidget *m_table = nullptr;
    QLineEdit *m_search = nullptr;
    QLabel *m_summary = nullptr;
};

#endif // IMS_RECOVERY_H
