#ifndef IMS_AVATAR_H
#define IMS_AVATAR_H

#include <QDialog>
#include <QObject>
#include <QPixmap>
#include <QString>
#include <QStringList>

class QLabel;
class QComboBox;

/*
 * Avatars: a human face generated as SVG from a handful of choices
 * (skin, hair style and colour, outfit, background, accessory) or an uploaded photo.
 * Choices are remembered per user in QSettings.
 */
struct AvatarSpec {
    int skin = 0;
    int hair = 0;
    int hairColor = 0;
    int outfit = 0;
    int background = 0;
    int accessory = 0;
    QString photoPath;          // when set and readable, the photo is used instead of the drawing
};

namespace Avatar {
AvatarSpec randomSpec();
AvatarSpec load(const QString &user);
void save(const QString &user, const AvatarSpec &spec);
QString svg(const AvatarSpec &spec);
// Round pixmap of the given size. `initials` is only used as a last-resort fallback.
QPixmap pixmap(const AvatarSpec &spec, int size, const QString &initials = QString());

QStringList skinNames();
QStringList hairNames();
QStringList hairColorNames();
QStringList outfitNames();
QStringList backgroundNames();
QStringList accessoryNames();
} // namespace Avatar

// Lets every place that shows the avatar (settings, status bar, overview) refresh together.
class AvatarNotifier : public QObject
{
    Q_OBJECT
public:
    static AvatarNotifier &instance();
signals:
    void changed();
private:
    AvatarNotifier() = default;
};

class AvatarDialog : public QDialog
{
    Q_OBJECT
public:
    explicit AvatarDialog(const QString &user, QWidget *parent = nullptr);

private:
    void updatePreview();
    void syncCombos();

    QString m_user;
    AvatarSpec m_spec;
    QLabel *m_preview = nullptr;
    QComboBox *m_hair = nullptr, *m_hairColor = nullptr, *m_skin = nullptr;
    QComboBox *m_outfit = nullptr, *m_background = nullptr, *m_accessory = nullptr;
    bool m_syncing = false;
};

#endif // IMS_AVATAR_H
