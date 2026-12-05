#ifndef IMS_STAFF_H
#define IMS_STAFF_H

#include <QDialog>
#include <QList>
#include <QMap>
#include <QString>

class QLineEdit;
class QComboBox;
class QDateEdit;
class QCheckBox;
class QDoubleSpinBox;
class QPlainTextEdit;
class QListWidget;
class QLabel;
class QPushButton;
class QFrame;
class QVBoxLayout;

/*
 * StaffDialog - one modern window for the three team tasks:
 *   AddEmployee      create an employee (temporary password is generated and shown once)
 *   EditEmployee     search the team, edit personal / job / pay / account details, reset password, unlock
 *   EditPermissions  grouped permission switches with one-click presets
 */
class StaffDialog : public QDialog
{
    Q_OBJECT
public:
    enum Mode { AddEmployee, EditEmployee, EditPermissions };
    explicit StaffDialog(Mode mode, QWidget *parent = nullptr);

signals:
    void changed();                  // something was saved

private:
    void buildList(QWidget *parent, QVBoxLayout *layout);
    QFrame *makeCard(const QString &title, const QString &sub, QVBoxLayout **body);
    QFrame *buildPermissions();
    void reloadList(int selectId = -1);
    void loadEmployee(int id);
    void clearForm();
    void applyPreset(const QString &preset);
    void setGroup(const QString &group, bool on);
    bool validate(QString *error) const;
    void save();
    bool saveEmployeeRow(int *newId, QString *tempPassword);
    bool savePermissions(int employeeId);
    void resetPassword();
    void unlockAccount();
    void updateHeader();

    Mode m_mode;
    int m_id = -1;                          // current employee (-1 = none / new)
    bool m_loading = false;

    QListWidget *m_list = nullptr;
    QLineEdit *m_search = nullptr;
    QLabel *m_avatar = nullptr;
    QLabel *m_title = nullptr;
    QLabel *m_sub = nullptr;
    QLabel *m_status = nullptr;
    QPushButton *m_save = nullptr;
    QPushButton *m_reset = nullptr;
    QPushButton *m_unlock = nullptr;
    QWidget *m_formArea = nullptr;

    QLineEdit *m_name = nullptr, *m_email = nullptr, *m_phone = nullptr, *m_address = nullptr;
    QComboBox *m_gender = nullptr;
    QDateEdit *m_dob = nullptr;
    QLineEdit *m_role = nullptr, *m_workEmail = nullptr;
    QComboBox *m_department = nullptr, *m_type = nullptr, *m_shift = nullptr;
    QDateEdit *m_hire = nullptr;
    QPlainTextEdit *m_notes = nullptr;
    QDoubleSpinBox *m_salary = nullptr, *m_bonus = nullptr;
    QCheckBox *m_active = nullptr, *m_force = nullptr;

    QMap<QString, QCheckBox *> m_perms;     // column name -> checkbox
    QMap<QString, QList<QString>> m_groups; // group title -> columns
};

#endif // IMS_STAFF_H
