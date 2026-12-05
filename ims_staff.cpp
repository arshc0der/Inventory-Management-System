#include "ims_staff.h"
#include "ims_theme.h"
#include "ims_toast.h"
#include "ims_avatar.h"
#include "globalfunctions.h"

#include <QLineEdit>
#include <QComboBox>
#include <QDateEdit>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QPlainTextEdit>
#include <QListWidget>
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <QScrollArea>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QApplication>
#include <QClipboard>
#include <QRegularExpression>
#include <QRandomGenerator>
#include <QUuid>
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
#include <QDate>
#include <QStyle>

namespace {

struct Perm { const char *key; const char *group; const char *label; };

// Order here is the order shown on screen.
const Perm kPerms[] = {
    {"dashboard_access",      "General",    "Open the dashboard"},
    {"activity_dashboard",    "General",    "View the activity log"},
    {"notification_dashboard","General",    "View notifications"},
    {"settings_dashboard",    "General",    "Open settings"},

    {"product_dashboard",     "Products",   "View products"},
    {"add_product",           "Products",   "Add products"},
    {"update_products",       "Products",   "Update products"},
    {"delete_products",       "Products",   "Delete products"},
    {"advance_view_products", "Products",   "Advanced view"},
    {"adjustment_Stock",      "Products",   "Adjust stock"},

    {"sales_dashboard",       "Sales",      "View sales"},
    {"add_sales",             "Sales",      "Add sales"},
    {"update_sales",          "Sales",      "Update sales"},
    {"delete_sales",          "Sales",      "Delete sales"},
    {"advance_view_sales",    "Sales",      "Advanced view"},

    {"orders_dashboard",      "Orders",     "View orders"},
    {"add_orders",            "Orders",     "Add orders"},
    {"update_orders",         "Orders",     "Update orders"},
    {"delete_orders",         "Orders",     "Delete orders"},
    {"advance_view_orders",   "Orders",     "Advanced view"},

    {"promotion_dashboard",   "Promotions", "View promotions"},
    {"add_promotion",         "Promotions", "Add promotions"},
    {"update_promotion",      "Promotions", "Update promotions"},
    {"delete_promotion",      "Promotions", "Delete promotions"},
    {"advance_view_promotion","Promotions", "Advanced view"},

    {"user_dashboard",        "Team",       "View employees"},
    {"add_employees",         "Team",       "Add employees"},
    {"update_employees",      "Team",       "Update employees"},
    {"delete_employees",      "Team",       "Delete employees"},
    {"advance_view_employees","Team",       "Advanced view"},
};

QString randomPassword()
{
    // 8 characters, like the original Add Employee window, but mixed so it is not trivially guessable
    const QString chars = "abcdefghjkmnpqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    QString p;
    for (int i = 0; i < 8; ++i)
        p += chars.at(int(QRandomGenerator::global()->bounded(chars.size())));
    return p;
}

QLabel *caption(const QString &text, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    l->setProperty("role", "muted");
    return l;
}

// caption above a field
QWidget *labelled(const QString &text, QWidget *field, QWidget *parent)
{
    auto *w = new QWidget(parent);
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(4);
    v->addWidget(caption(text, w));
    v->addWidget(field);
    return w;
}
} // namespace

// ---------------------------------------------------------------------------
QFrame *StaffDialog::makeCard(const QString &title, const QString &sub, QVBoxLayout **body)
{
    auto *f = new QFrame(m_formArea);
    f->setProperty("role", "card");
    auto *v = new QVBoxLayout(f);
    v->setContentsMargins(20, 16, 20, 18);
    v->setSpacing(10);
    auto *t = new QLabel(title, f);
    t->setProperty("role", "heading");
    v->addWidget(t);
    if (!sub.isEmpty())
        v->addWidget(caption(sub, f));
    *body = v;
    return f;
}

StaffDialog::StaffDialog(Mode mode, QWidget *parent)
    : QDialog(parent), m_mode(mode)
{
    setProperty("ims_managed", true);
    setModal(true);
    setWindowTitle(mode == AddEmployee ? tr("Add employee")
                   : mode == EditEmployee ? tr("Update employee")
                                          : tr("Update permissions"));
    resize(1080, 740);
    setMinimumSize(760, 520);

    auto *root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ---- left: team list (edit modes) ------------------------------------
    if (mode != AddEmployee) {
        auto *side = new QFrame(this);
        side->setProperty("role", "card");
        side->setFixedWidth(300);
        auto *sv = new QVBoxLayout(side);
        sv->setContentsMargins(14, 16, 14, 12);
        sv->setSpacing(8);
        buildList(side, sv);
        root->addWidget(side);
    }

    // ---- right: header + scrolling form + footer -------------------------
    auto *right = new QWidget(this);
    auto *rv = new QVBoxLayout(right);
    rv->setContentsMargins(24, 20, 24, 16);
    rv->setSpacing(12);

    auto *head = new QHBoxLayout;
    head->setSpacing(14);
    m_avatar = new QLabel(right);
    m_avatar->setFixedSize(60, 60);
    head->addWidget(m_avatar);
    auto *tv = new QVBoxLayout;
    tv->setSpacing(2);
    m_title = new QLabel(right);
    m_title->setProperty("role", "title");
    m_sub = new QLabel(right);
    m_sub->setProperty("role", "muted");
    tv->addWidget(m_title);
    tv->addWidget(m_sub);
    head->addLayout(tv, 1);
    m_reset = new QPushButton(tr("Reset password"), right);
    m_unlock = new QPushButton(tr("Unlock account"), right);
    for (QPushButton *b : {m_reset, m_unlock}) {
        b->setCursor(Qt::PointingHandCursor);
        b->setVisible(mode == EditEmployee);
        head->addWidget(b);
    }
    rv->addLayout(head);

    auto *scroll = new QScrollArea(right);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    m_formArea = new QWidget(scroll);
    scroll->setWidget(m_formArea);
    auto *fv = new QVBoxLayout(m_formArea);
    fv->setContentsMargins(0, 0, 6, 0);
    fv->setSpacing(14);

    const bool admin = GlobalFunctions::is_admin();
    QVBoxLayout *body = nullptr;

    if (mode != EditPermissions) {
        // ---- personal -------------------------------------------------------
        fv->addWidget(makeCard(tr("Personal details"), tr("Fields marked * are required."), &body));
        m_name = new QLineEdit; m_name->setPlaceholderText(tr("Full name"));
        m_email = new QLineEdit; m_email->setPlaceholderText(tr("name@company.com"));
        m_phone = new QLineEdit; m_phone->setPlaceholderText(tr("Phone number"));
        m_address = new QLineEdit; m_address->setPlaceholderText(tr("Street, city"));
        m_gender = new QComboBox; m_gender->addItems({tr("Male"), tr("Female"), tr("Other"), tr("Prefer not to say")});
        m_dob = new QDateEdit; m_dob->setCalendarPopup(true); m_dob->setDisplayFormat("dd MMM yyyy");
        m_dob->setMinimumDate(QDate(1900, 1, 1)); m_dob->setSpecialValueText(tr("Not set")); m_dob->setDate(QDate(1900, 1, 1));
        auto *g = new QGridLayout;
        g->setHorizontalSpacing(16);
        g->setVerticalSpacing(10);
        g->addWidget(labelled(tr("Full name *"), m_name, m_formArea), 0, 0);
        g->addWidget(labelled(tr("Email *"), m_email, m_formArea), 0, 1);
        g->addWidget(labelled(tr("Phone"), m_phone, m_formArea), 1, 0);
        g->addWidget(labelled(tr("Gender"), m_gender, m_formArea), 1, 1);
        g->addWidget(labelled(tr("Date of birth"), m_dob, m_formArea), 2, 0);
        g->addWidget(labelled(tr("Address"), m_address, m_formArea), 2, 1);
        g->setColumnStretch(0, 1);
        g->setColumnStretch(1, 1);
        body->addLayout(g);

        // ---- job --------------------------------------------------------------
        fv->addWidget(makeCard(tr("Job"), QString(), &body));
        m_role = new QLineEdit; m_role->setPlaceholderText(tr("e.g. Store manager"));
        m_department = new QComboBox; m_department->setEditable(true);
        {
            QSqlQuery dq;
            QStringList deps = {"Operations", "Sales", "Inventory", "Finance", "Logistics", "Support", "Marketing", "HR"};
            if (dq.exec("SELECT DISTINCT department FROM employees WHERE department IS NOT NULL AND department <> ''")) {
                while (dq.next())
                    if (!deps.contains(dq.value(0).toString(), Qt::CaseInsensitive))
                        deps << dq.value(0).toString();
            }
            deps.sort(Qt::CaseInsensitive);
            m_department->addItems(deps);
        }
        m_type = new QComboBox; m_type->addItems({"full-time", "part-time", "contract", "intern"});
        m_hire = new QDateEdit(QDate::currentDate()); m_hire->setCalendarPopup(true); m_hire->setDisplayFormat("dd MMM yyyy");
        m_shift = new QComboBox; m_shift->setEditable(true);
        m_shift->addItems({"09:00-18:00", "10:00-19:00", "07:00-16:00", "14:00-22:00", "Flexible"});
        m_workEmail = new QLineEdit; m_workEmail->setPlaceholderText(tr("Work email (optional)"));
        m_notes = new QPlainTextEdit; m_notes->setPlaceholderText(tr("Notes"));
        m_notes->setFixedHeight(70);
        auto *g2 = new QGridLayout;
        g2->setHorizontalSpacing(16);
        g2->setVerticalSpacing(10);
        g2->addWidget(labelled(tr("Role *"), m_role, m_formArea), 0, 0);
        g2->addWidget(labelled(tr("Department"), m_department, m_formArea), 0, 1);
        g2->addWidget(labelled(tr("Employment type"), m_type, m_formArea), 1, 0);
        g2->addWidget(labelled(tr("Hire date *"), m_hire, m_formArea), 1, 1);
        g2->addWidget(labelled(tr("Shift"), m_shift, m_formArea), 2, 0);
        g2->addWidget(labelled(tr("Work email"), m_workEmail, m_formArea), 2, 1);
        g2->addWidget(labelled(tr("Notes"), m_notes, m_formArea), 3, 0, 1, 2);
        g2->setColumnStretch(0, 1);
        g2->setColumnStretch(1, 1);
        body->addLayout(g2);

        // ---- pay (administrators only) -----------------------------------------
        m_salary = new QDoubleSpinBox; m_salary->setRange(0, 1e9); m_salary->setDecimals(2); m_salary->setGroupSeparatorShown(true);
        m_bonus = new QDoubleSpinBox; m_bonus->setRange(0, 1e9); m_bonus->setDecimals(2); m_bonus->setGroupSeparatorShown(true);
        if (admin) {
            fv->addWidget(makeCard(tr("Pay"), tr("Only administrators can see and change pay."), &body));
            auto *g3 = new QGridLayout;
            g3->setHorizontalSpacing(16);
            g3->addWidget(labelled(tr("Salary"), m_salary, m_formArea), 0, 0);
            g3->addWidget(labelled(tr("Bonus"), m_bonus, m_formArea), 0, 1);
            g3->setColumnStretch(0, 1);
            g3->setColumnStretch(1, 1);
            body->addLayout(g3);
        }

        // ---- account --------------------------------------------------------------
        fv->addWidget(makeCard(tr("Account"), mode == AddEmployee
                               ? tr("A temporary password is generated when you save. Give it to the employee; they must change it at first sign-in.")
                               : tr("Control whether this person can sign in."), &body));
        m_active = new QCheckBox(tr("Account is active"));
        m_active->setChecked(true);
        m_force = new QCheckBox(tr("Require a new password at next sign-in"));
        m_force->setChecked(true);
        body->addWidget(m_active);
        body->addWidget(m_force);
    }

    if (mode != EditEmployee)
        fv->addWidget(buildPermissions());
    fv->addStretch(1);
    rv->addWidget(scroll, 1);

    // ---- footer --------------------------------------------------------------------
    auto *foot = new QHBoxLayout;
    m_status = new QLabel(right);
    m_status->setProperty("role", "muted");
    foot->addWidget(m_status, 1);
    auto *cancel = new QPushButton(tr("Close"), right);
    m_save = new QPushButton(mode == AddEmployee ? tr("Create employee") : tr("Save changes"), right);
    m_save->setProperty("role", "primary");
    cancel->setCursor(Qt::PointingHandCursor);
    m_save->setCursor(Qt::PointingHandCursor);
    foot->addWidget(cancel);
    foot->addWidget(m_save);
    rv->addLayout(foot);
    root->addWidget(right, 1);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_save, &QPushButton::clicked, this, [this]() { save(); });
    connect(m_reset, &QPushButton::clicked, this, [this]() { resetPassword(); });
    connect(m_unlock, &QPushButton::clicked, this, [this]() { unlockAccount(); });

    if (mode == AddEmployee) {
        clearForm();
        applyPreset("staff");
    } else {
        reloadList();
        m_save->setEnabled(false);
    }
    updateHeader();
}

// ---------------------------------------------------------------------------
void StaffDialog::buildList(QWidget *parent, QVBoxLayout *layout)
{
    auto *t = new QLabel(tr("Team"), parent);
    t->setProperty("role", "heading");
    layout->addWidget(t);
    m_search = new QLineEdit(parent);
    m_search->setPlaceholderText(tr("Search name, role or email"));
    m_search->setClearButtonEnabled(true);
    layout->addWidget(m_search);
    m_list = new QListWidget(parent);
    m_list->setFrameShape(QFrame::NoFrame);
    m_list->setFocusPolicy(Qt::NoFocus);
    layout->addWidget(m_list, 1);

    connect(m_search, &QLineEdit::textChanged, this, [this]() { reloadList(m_id); });
    connect(m_list, &QListWidget::currentItemChanged, this, [this](QListWidgetItem *cur) {
        if (cur && !m_loading)
            loadEmployee(cur->data(Qt::UserRole).toInt());
    });
}

void StaffDialog::reloadList(int selectId)
{
    if (!m_list)
        return;
    m_loading = true;
    m_list->clear();
    const QString like = "%" + m_search->text().trimmed() + "%";
    QSqlQuery q;
    q.prepare("SELECT employee_id, name, COALESCE(role,''), is_active FROM employees "
              "WHERE name LIKE ? OR role LIKE ? OR email LIKE ? ORDER BY name");
    q.addBindValue(like);
    q.addBindValue(like);
    q.addBindValue(like);
    int row = -1, i = 0;
    if (q.exec()) {
        while (q.next()) {
            const int id = q.value(0).toInt();
            auto *it = new QListWidgetItem(QString("%1\n%2%3").arg(q.value(1).toString(), q.value(2).toString(),
                                                                    q.value(3).toInt() ? QString() : tr("   |   inactive")),
                                           m_list);
            it->setData(Qt::UserRole, id);
            if (id == selectId)
                row = i;
            ++i;
        }
    }
    if (row >= 0)
        m_list->setCurrentRow(row);
    m_loading = false;
    if (m_list->count() == 0)
        m_status->setText(tr("No employees match."));
}

// ---------------------------------------------------------------------------
QFrame *StaffDialog::buildPermissions()
{
    QVBoxLayout *body = nullptr;
    QFrame *card = makeCard(tr("Permissions"), tr("Choose what this person can see and do. Presets are a quick starting point."), &body);

    auto *presets = new QHBoxLayout;
    presets->setSpacing(8);
    const struct { const char *text; const char *key; } list[] = {
        {"No access", "none"}, {"Viewer", "viewer"}, {"Staff", "staff"}, {"Manager", "manager"}, {"Full access", "full"}};
    for (const auto &p : list) {
        auto *b = new QPushButton(tr(p.text));
        b->setCursor(Qt::PointingHandCursor);
        const QString key = p.key;
        connect(b, &QPushButton::clicked, this, [this, key]() { applyPreset(key); });
        presets->addWidget(b);
    }
    presets->addStretch(1);
    body->addLayout(presets);

    // group by title, keeping declaration order
    QStringList order;
    for (const Perm &p : kPerms) {
        const QString g = p.group;
        if (!order.contains(g))
            order << g;
        m_groups[g].append(p.key);
    }

    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(16);
    grid->setVerticalSpacing(12);
    int idx = 0;
    for (const QString &g : order) {
        auto *box = new QFrame;
        box->setProperty("role", "card");
        auto *v = new QVBoxLayout(box);
        v->setContentsMargins(14, 10, 14, 12);
        v->setSpacing(6);
        auto *hrow = new QHBoxLayout;
        auto *gt = new QLabel(g);
        gt->setProperty("role", "heading");
        auto *all = new QPushButton(tr("All"));
        auto *none = new QPushButton(tr("None"));
        for (QPushButton *b : {all, none}) {
            b->setProperty("role", "ghost");
            b->setCursor(Qt::PointingHandCursor);
        }
        hrow->addWidget(gt, 1);
        hrow->addWidget(all);
        hrow->addWidget(none);
        v->addLayout(hrow);
        connect(all, &QPushButton::clicked, this, [this, g]() { setGroup(g, true); });
        connect(none, &QPushButton::clicked, this, [this, g]() { setGroup(g, false); });

        for (const Perm &p : kPerms) {
            if (g != QLatin1String(p.group))
                continue;
            auto *cb = new QCheckBox(tr(p.label));
            m_perms.insert(p.key, cb);
            v->addWidget(cb);
        }
        v->addStretch(1);
        grid->addWidget(box, idx / 2, idx % 2);
        ++idx;
    }
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);
    body->addLayout(grid);
    return card;
}

void StaffDialog::setGroup(const QString &group, bool on)
{
    for (const QString &k : m_groups.value(group)) {
        if (QCheckBox *cb = m_perms.value(k))
            cb->setChecked(on);
    }
}

void StaffDialog::applyPreset(const QString &preset)
{
    for (auto it = m_perms.constBegin(); it != m_perms.constEnd(); ++it) {
        const QString k = it.key();
        bool on = false;
        const bool isView = k.endsWith("_dashboard") || k.startsWith("advance_view") || k == "dashboard_access";
        const bool isAdd = k.startsWith("add_");
        const bool isUpdate = k.startsWith("update_") || k == "adjustment_Stock";
        const bool isDelete = k.startsWith("delete_");
        const bool isTeam = k.endsWith("_employees") || k == "user_dashboard";
        const bool isSettings = k == "settings_dashboard";
        if (preset == "full")         on = true;
        else if (preset == "manager") on = !(isDelete && isTeam) && !(k == "add_employees" || k == "update_employees");
        else if (preset == "staff")   on = (isView && !isTeam && !isSettings) || ((isAdd || isUpdate) && !isTeam);
        else if (preset == "viewer")  on = isView && !isTeam && !isSettings;
        it.value()->setChecked(on);
    }
}

// ---------------------------------------------------------------------------
void StaffDialog::updateHeader()
{
    QString name = m_name ? m_name->text().trimmed() : QString();
    if (m_mode == AddEmployee) {
        m_title->setText(tr("New employee"));
        m_sub->setText(tr("Fill in the details and choose permissions."));
        m_avatar->setPixmap(Avatar::pixmap(Avatar::load(name.isEmpty() ? "new" : name), 60, name.isEmpty() ? "N" : name));
        return;
    }
    if (m_id < 0) {
        m_title->setText(m_mode == EditPermissions ? tr("Update permissions") : tr("Update employee"));
        m_sub->setText(tr("Pick someone from the team list."));
        m_avatar->setPixmap(Avatar::pixmap(Avatar::load("team"), 60, "T"));
        return;
    }
    QSqlQuery q;
    q.prepare("SELECT name, COALESCE(role,''), COALESCE(department,''), is_active, account_locked FROM employees WHERE employee_id = ?");
    q.addBindValue(m_id);
    if (q.exec() && q.next()) {
        const QString n = q.value(0).toString();
        m_title->setText(n);
        m_sub->setText(QString("%1%2%3").arg(q.value(1).toString(),
                                              q.value(2).toString().isEmpty() ? QString() : "   |   " + q.value(2).toString(),
                                              q.value(3).toInt() ? QString() : tr("   |   inactive")));
        m_avatar->setPixmap(Avatar::pixmap(Avatar::load(n), 60, n));
        m_unlock->setEnabled(q.value(4).toInt() == 1);
    }
}

void StaffDialog::clearForm()
{
    m_loading = true;
    if (m_name) {
        m_name->clear(); m_email->clear(); m_phone->clear(); m_address->clear();
        m_gender->setCurrentIndex(0);
        m_dob->setDate(m_dob->minimumDate());
        m_role->clear(); m_workEmail->clear(); m_notes->clear();
        m_department->setCurrentIndex(0);
        m_type->setCurrentIndex(0);
        m_hire->setDate(QDate::currentDate());
        m_shift->setCurrentIndex(0);
        m_salary->setValue(0); m_bonus->setValue(0);
        m_active->setChecked(true);
        m_force->setChecked(true);
    }
    for (QCheckBox *cb : m_perms)
        cb->setChecked(false);
    m_loading = false;
}

void StaffDialog::loadEmployee(int id)
{
    m_id = id;
    m_loading = true;
    clearForm();

    QSqlQuery q;
    q.prepare("SELECT name, email, COALESCE(phone_number,''), COALESCE(address,''), COALESCE(gender,''), COALESCE(date_of_birth,''), "
              "COALESCE(role,''), COALESCE(department,''), COALESCE(employee_type,'full-time'), COALESCE(hire_date,''), "
              "COALESCE(shift_timing,''), COALESCE(work_email,''), COALESCE(notes,''), COALESCE(salary,0), COALESCE(bonus,0), "
              "is_active, force_password_change FROM employees WHERE employee_id = ?");
    q.addBindValue(id);
    if (q.exec() && q.next() && m_name) {
        m_name->setText(q.value(0).toString());
        m_email->setText(q.value(1).toString());
        m_phone->setText(q.value(2).toString());
        m_address->setText(q.value(3).toString());
        const int gi = m_gender->findText(q.value(4).toString());
        m_gender->setCurrentIndex(gi >= 0 ? gi : 0);
        const QDate dob = QDate::fromString(q.value(5).toString(), "yyyy-MM-dd");
        m_dob->setDate(dob.isValid() ? dob : m_dob->minimumDate());
        m_role->setText(q.value(6).toString());
        m_department->setCurrentText(q.value(7).toString());
        const int ti = m_type->findText(q.value(8).toString());
        m_type->setCurrentIndex(ti >= 0 ? ti : 0);
        const QDate hire = QDate::fromString(q.value(9).toString(), "yyyy-MM-dd");
        m_hire->setDate(hire.isValid() ? hire : QDate::currentDate());
        m_shift->setCurrentText(q.value(10).toString());
        m_workEmail->setText(q.value(11).toString());
        m_notes->setPlainText(q.value(12).toString());
        m_salary->setValue(q.value(13).toDouble());
        m_bonus->setValue(q.value(14).toDouble());
        m_active->setChecked(q.value(15).toInt() == 1);
        m_force->setChecked(q.value(16).toInt() == 1);
    }

    // permissions
    if (!m_perms.isEmpty()) {
        QSqlQuery pq;
        pq.prepare("SELECT * FROM permissions WHERE user_id = ?");
        pq.addBindValue(id);
        if (pq.exec() && pq.next()) {
            for (auto it = m_perms.constBegin(); it != m_perms.constEnd(); ++it) {
                const int col = pq.record().indexOf(it.key());
                if (col >= 0)
                    it.value()->setChecked(pq.value(col).toInt() == 1);
            }
        }
    }
    m_loading = false;
    m_save->setEnabled(true);
    m_status->clear();
    updateHeader();
}

// ---------------------------------------------------------------------------
bool StaffDialog::validate(QString *error) const
{
    if (m_mode == EditPermissions)
        return true;
    static const QRegularExpression mail("^[^@\\s]+@[^@\\s]+\\.[^@\\s]+$");
    if (m_name->text().trimmed().isEmpty())        { *error = tr("Please enter the employee's name."); return false; }
    if (!mail.match(m_email->text().trimmed()).hasMatch()) { *error = tr("Please enter a valid email address."); return false; }
    if (m_role->text().trimmed().isEmpty())        { *error = tr("Please enter a role."); return false; }
    if (!m_workEmail->text().trimmed().isEmpty() && !mail.match(m_workEmail->text().trimmed()).hasMatch())
        { *error = tr("The work email is not valid."); return false; }
    return true;
}

bool StaffDialog::savePermissions(int employeeId)
{
    QSqlQuery chk;
    chk.prepare("SELECT COUNT(*) FROM permissions WHERE user_id = ?");
    chk.addBindValue(employeeId);
    const bool exists = chk.exec() && chk.next() && chk.value(0).toInt() > 0;

    QStringList cols, marks, sets;
    QList<int> vals;
    for (auto it = m_perms.constBegin(); it != m_perms.constEnd(); ++it) {
        cols << it.key();
        marks << "?";
        sets << it.key() + " = ?";
        vals << (it.value()->isChecked() ? 1 : 0);
    }
    QSqlQuery q;
    if (exists) {
        q.prepare("UPDATE permissions SET " + sets.join(", ") + " WHERE user_id = ?");
        for (int v : vals) q.addBindValue(v);
        q.addBindValue(employeeId);
    } else {
        q.prepare("INSERT INTO permissions (user_id, " + cols.join(", ") + ") VALUES (?, " + marks.join(", ") + ")");
        q.addBindValue(employeeId);
        for (int v : vals) q.addBindValue(v);
    }
    if (!q.exec()) {
        m_status->setText(tr("Could not save permissions: %1").arg(q.lastError().text()));
        return false;
    }
    return true;
}

bool StaffDialog::saveEmployeeRow(int *newId, QString *tempPassword)
{
    const bool admin = GlobalFunctions::is_admin();
    const QString dob = (m_dob->date() == m_dob->minimumDate()) ? QString() : m_dob->date().toString("yyyy-MM-dd");
    QSqlQuery q;

    if (m_mode == AddEmployee) {
        *tempPassword = randomPassword();
        const QString salt = QUuid::createUuid().toString(QUuid::WithoutBraces);
        const QString hash = GlobalFunctions::hashPasswordWithSalt(*tempPassword, salt);
        q.prepare("INSERT INTO employees (name, email, phone_number, address, gender, date_of_birth, role, department, employee_type, "
                  "hire_date, join_date, shift_timing, work_email, notes, salary, bonus, is_active, status, employment_status, "
                  "force_password_change, password_hash, password_salt) "
                  "VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)");
        q.addBindValue(m_name->text().trimmed());
        q.addBindValue(m_email->text().trimmed());
        q.addBindValue(m_phone->text().trimmed());
        q.addBindValue(m_address->text().trimmed());
        q.addBindValue(m_gender->currentText());
        q.addBindValue(dob);
        q.addBindValue(m_role->text().trimmed());
        q.addBindValue(m_department->currentText().trimmed());
        q.addBindValue(m_type->currentText());
        q.addBindValue(m_hire->date().toString("yyyy-MM-dd"));
        q.addBindValue(m_hire->date().toString("yyyy-MM-dd"));
        q.addBindValue(m_shift->currentText().trimmed());
        q.addBindValue(m_workEmail->text().trimmed());
        q.addBindValue(m_notes->toPlainText().trimmed());
        q.addBindValue(admin ? m_salary->value() : 0.0);
        q.addBindValue(admin ? m_bonus->value() : 0.0);
        q.addBindValue(m_active->isChecked() ? 1 : 0);
        q.addBindValue(m_active->isChecked() ? "active" : "inactive");
        q.addBindValue(m_active->isChecked() ? "Employed" : "Inactive");
        q.addBindValue(m_force->isChecked() ? 1 : 0);
        q.addBindValue(hash);
        q.addBindValue(salt);
        if (!q.exec()) {
            const QString e = q.lastError().text();
            m_status->setText(e.contains("UNIQUE", Qt::CaseInsensitive) ? tr("An employee with this email already exists.")
                                                                         : tr("Could not save: %1").arg(e));
            return false;
        }
        *newId = q.lastInsertId().toInt();
        return true;
    }

    // update
    QString sql = "UPDATE employees SET name=?, email=?, phone_number=?, address=?, gender=?, date_of_birth=?, role=?, department=?, "
                  "employee_type=?, hire_date=?, shift_timing=?, work_email=?, notes=?, is_active=?, status=?, employment_status=?, "
                  "force_password_change=?, updated_at=CURRENT_TIMESTAMP";
    if (admin)
        sql += ", salary=?, bonus=?";
    sql += " WHERE employee_id=?";
    q.prepare(sql);
    q.addBindValue(m_name->text().trimmed());
    q.addBindValue(m_email->text().trimmed());
    q.addBindValue(m_phone->text().trimmed());
    q.addBindValue(m_address->text().trimmed());
    q.addBindValue(m_gender->currentText());
    q.addBindValue(dob);
    q.addBindValue(m_role->text().trimmed());
    q.addBindValue(m_department->currentText().trimmed());
    q.addBindValue(m_type->currentText());
    q.addBindValue(m_hire->date().toString("yyyy-MM-dd"));
    q.addBindValue(m_shift->currentText().trimmed());
    q.addBindValue(m_workEmail->text().trimmed());
    q.addBindValue(m_notes->toPlainText().trimmed());
    q.addBindValue(m_active->isChecked() ? 1 : 0);
    q.addBindValue(m_active->isChecked() ? "active" : "inactive");
    q.addBindValue(m_active->isChecked() ? "Employed" : "Inactive");
    q.addBindValue(m_force->isChecked() ? 1 : 0);
    if (admin) {
        q.addBindValue(m_salary->value());
        q.addBindValue(m_bonus->value());
    }
    q.addBindValue(m_id);
    if (!q.exec()) {
        const QString e = q.lastError().text();
        m_status->setText(e.contains("UNIQUE", Qt::CaseInsensitive) ? tr("Another employee already uses this email.")
                                                                     : tr("Could not save: %1").arg(e));
        return false;
    }
    *newId = m_id;
    return true;
}

void StaffDialog::save()
{
    QString err;
    if (!validate(&err)) {
        m_status->setText(err);
        Toast::notify(this, err, Toast::Warning);
        return;
    }

    if (m_mode == EditPermissions) {
        if (m_id < 0)
            return;
        if (!GlobalFunctions::is_admin()) {
            Toast::notify(this, tr("Only administrators can change permissions."), Toast::Warning);
            return;
        }
        if (savePermissions(m_id)) {
            GlobalFunctions::audit_logs("Update Permissions", "Permissions updated for employee id " + QString::number(m_id));
            m_status->setText(tr("Permissions saved."));
            Toast::notify(this, tr("Permissions saved"), Toast::Success);
            emit changed();
        }
        return;
    }

    int id = -1;
    QString temp;
    if (!saveEmployeeRow(&id, &temp))
        return;

    if (m_mode == AddEmployee) {
        savePermissions(id);
        GlobalFunctions::audit_logs("Add Employee", "Employee added: " + m_name->text().trimmed());
        emit changed();

        // show the temporary password once, with a copy button
        QMessageBox box(this);
        box.setWindowTitle(tr("Employee created"));
        box.setText(tr("<b>%1</b> was added.").arg(m_name->text().trimmed().toHtmlEscaped()));
        box.setInformativeText(tr("Temporary password:  %1\n\nShare it securely. They will be asked to choose a new one at first sign-in.").arg(temp));
        QPushButton *copy = box.addButton(tr("Copy password"), QMessageBox::ActionRole);
        box.addButton(QMessageBox::Ok);
        box.exec();
        if (box.clickedButton() == copy)
            QApplication::clipboard()->setText(temp);
        accept();
        return;
    }

    GlobalFunctions::audit_logs("Update Employee", "Employee updated: " + m_name->text().trimmed());
    m_status->setText(tr("Saved."));
    Toast::notify(this, tr("Employee saved"), Toast::Success);
    emit changed();
    reloadList(id);
    updateHeader();
}

void StaffDialog::resetPassword()
{
    if (m_id < 0)
        return;
    if (QMessageBox::question(this, tr("Reset password"),
                              tr("Generate a new temporary password for %1? Their old password stops working immediately.")
                                  .arg(m_name->text())) != QMessageBox::Yes)
        return;
    const QString temp = randomPassword();
    const QString salt = QUuid::createUuid().toString(QUuid::WithoutBraces);
    QSqlQuery q;
    q.prepare("UPDATE employees SET password_hash=?, password_salt=?, force_password_change=1, failed_login_attempts=0, "
              "account_locked=0, updated_at=CURRENT_TIMESTAMP WHERE employee_id=?");
    q.addBindValue(GlobalFunctions::hashPasswordWithSalt(temp, salt));
    q.addBindValue(salt);
    q.addBindValue(m_id);
    if (!q.exec()) {
        Toast::notify(this, tr("Could not reset: %1").arg(q.lastError().text()), Toast::Error);
        return;
    }
    GlobalFunctions::audit_logs("Reset Password", "Password reset for employee id " + QString::number(m_id));
    m_force->setChecked(true);
    QMessageBox box(this);
    box.setWindowTitle(tr("Password reset"));
    box.setText(tr("New temporary password:  %1").arg(temp));
    QPushButton *copy = box.addButton(tr("Copy"), QMessageBox::ActionRole);
    box.addButton(QMessageBox::Ok);
    box.exec();
    if (box.clickedButton() == copy)
        QApplication::clipboard()->setText(temp);
    updateHeader();
}

void StaffDialog::unlockAccount()
{
    if (m_id < 0)
        return;
    QSqlQuery q;
    q.prepare("UPDATE employees SET account_locked=0, failed_login_attempts=0, lockout_time=NULL WHERE employee_id=?");
    q.addBindValue(m_id);
    if (q.exec()) {
        GlobalFunctions::audit_logs("Unlock Account", "Account unlocked for employee id " + QString::number(m_id));
        Toast::notify(this, tr("Account unlocked"), Toast::Success);
        updateHeader();
    }
}
