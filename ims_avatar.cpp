#include "ims_avatar.h"
#include "ims_theme.h"

#include <QLabel>
#include <QComboBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFileDialog>
#include <QFileInfo>
#include <QSettings>
#include <QPainter>
#include <QPainterPath>
#include <QRandomGenerator>
#include <QColor>
#include <QFont>

namespace {

const char *const kSkin[]      = {"#FFDBB4", "#F1C27D", "#E0A370", "#C68642", "#8D5524", "#5C3A21"};
const char *const kSkinName[]  = {"Light", "Fair", "Tan", "Brown", "Deep", "Dark"};
const char *const kHairCol[]   = {"#2C222B", "#4A312C", "#724133", "#B58143", "#E6C35C", "#C93305", "#9E9E9E", "#3D7FFF"};
const char *const kHairColN[]  = {"Black", "Dark brown", "Brown", "Auburn", "Blonde", "Red", "Grey", "Blue"};
const char *const kOutfit[]    = {"#0F62FE", "#8A3FFC", "#007D79", "#D02670", "#C45500", "#198038", "#393939", "#F1C21B"};
const char *const kOutfitN[]   = {"Blue", "Purple", "Teal", "Magenta", "Orange", "Green", "Charcoal", "Yellow"};
const char *const kHairN[]     = {"Short", "Cropped", "Long", "Bun", "Curly", "Side part", "Bald", "Ponytail"};
const char *const kAccN[]      = {"None", "Glasses", "Sunglasses", "Earrings", "Headband"};
const char *const kBgN[]       = {"Sky", "Sunset", "Mint", "Lilac", "Night", "Forest", "Gold", "Rose", "Ocean", "Slate"};
const char *kBgA[] = {"#A6C8FF", "#FFB784", "#9EF0F0", "#D4BBFF", "#4C4C4C", "#A7F0BA", "#FDDC69", "#FFD6E8", "#33B1FF", "#D0D0D0"};
const char *kBgB[] = {"#4589FF", "#FF7EB6", "#3DDBD9", "#A56EFF", "#161616", "#42BE65", "#F1C21B", "#EE5396", "#0043CE", "#6F6F6F"};

template <typename T, int N>
QStringList names(T (&arr)[N])
{
    QStringList l;
    for (int i = 0; i < N; ++i)
        l << QString::fromLatin1(arr[i]);
    return l;
}

template <typename T, int N>
constexpr int arrCount(T (&)[N]) { return N; }

int clampIdx(int v, int n) { return (v < 0 || v >= n) ? 0 : v; }
} // namespace

QStringList Avatar::skinNames()       { return names(kSkinName); }
QStringList Avatar::hairNames()       { return names(kHairN); }
QStringList Avatar::hairColorNames()  { return names(kHairColN); }
QStringList Avatar::outfitNames()     { return names(kOutfitN); }
QStringList Avatar::backgroundNames() { return names(kBgN); }
QStringList Avatar::accessoryNames()  { return names(kAccN); }

AvatarSpec Avatar::randomSpec()
{
    auto *r = QRandomGenerator::global();
    AvatarSpec s;
    s.skin = r->bounded(arrCount(kSkin));
    s.hair = r->bounded(arrCount(kHairN));
    s.hairColor = r->bounded(arrCount(kHairCol));
    s.outfit = r->bounded(arrCount(kOutfit));
    s.background = r->bounded(arrCount(kBgN));
    s.accessory = r->bounded(arrCount(kAccN));
    return s;
}

AvatarSpec Avatar::load(const QString &user)
{
    QSettings st("IMS", "InventoryManagementSystem");
    const QString k = "avatar/" + user + "/";
    if (!st.contains(k + "skin")) {
        // first run for this user: a stable pseudo-random avatar derived from the name
        quint32 h = 2166136261u;
        for (const QChar &c : user)
            h = (h ^ c.unicode()) * 16777619u;
        QRandomGenerator g(h);
        AvatarSpec s;
        s.skin = g.bounded(arrCount(kSkin));
        s.hair = g.bounded(arrCount(kHairN));
        s.hairColor = g.bounded(arrCount(kHairCol));
        s.outfit = g.bounded(arrCount(kOutfit));
        s.background = g.bounded(arrCount(kBgN));
        s.accessory = g.bounded(arrCount(kAccN));
        return s;
    }
    AvatarSpec s;
    s.skin = clampIdx(st.value(k + "skin").toInt(), arrCount(kSkin));
    s.hair = clampIdx(st.value(k + "hair").toInt(), arrCount(kHairN));
    s.hairColor = clampIdx(st.value(k + "hairColor").toInt(), arrCount(kHairCol));
    s.outfit = clampIdx(st.value(k + "outfit").toInt(), arrCount(kOutfit));
    s.background = clampIdx(st.value(k + "background").toInt(), arrCount(kBgN));
    s.accessory = clampIdx(st.value(k + "accessory").toInt(), arrCount(kAccN));
    s.photoPath = st.value(k + "photo").toString();
    return s;
}

void Avatar::save(const QString &user, const AvatarSpec &s)
{
    QSettings st("IMS", "InventoryManagementSystem");
    const QString k = "avatar/" + user + "/";
    st.setValue(k + "skin", s.skin);
    st.setValue(k + "hair", s.hair);
    st.setValue(k + "hairColor", s.hairColor);
    st.setValue(k + "outfit", s.outfit);
    st.setValue(k + "background", s.background);
    st.setValue(k + "accessory", s.accessory);
    st.setValue(k + "photo", s.photoPath);
    emit AvatarNotifier::instance().changed();
}

AvatarNotifier &AvatarNotifier::instance()
{
    static AvatarNotifier n;
    return n;
}

// ---------------------------------------------------------------------------
// SVG drawing (200 x 200 canvas, clipped to a circle)
// ---------------------------------------------------------------------------
QString Avatar::svg(const AvatarSpec &s)
{
    const QColor skin(kSkin[clampIdx(s.skin, arrCount(kSkin))]);
    const QString skinC = skin.name();
    const QString shade = skin.darker(118).name();
    const QString hair = kHairCol[clampIdx(s.hairColor, arrCount(kHairCol))];
    const QString hairDark = QColor(hair).darker(135).name();
    const QString outfit = kOutfit[clampIdx(s.outfit, arrCount(kOutfit))];
    const int bg = clampIdx(s.background, arrCount(kBgN));
    const int style = clampIdx(s.hair, arrCount(kHairN));
    const int acc = clampIdx(s.accessory, arrCount(kAccN));

    QString o;
    o += "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 200 200\" width=\"256\" height=\"256\">";
    o += "<defs><linearGradient id=\"bg\" x1=\"0\" y1=\"0\" x2=\"1\" y2=\"1\"><stop offset=\"0\" stop-color=\"" + QString(kBgA[bg])
       + "\"/><stop offset=\"1\" stop-color=\"" + QString(kBgB[bg]) + "\"/></linearGradient>"
       + "<clipPath id=\"clip\"><circle cx=\"100\" cy=\"100\" r=\"100\"/></clipPath></defs>";
    o += "<g clip-path=\"url(#clip)\">";
    o += "<rect width=\"200\" height=\"200\" fill=\"url(#bg)\"/>";
    o += "<circle cx=\"165\" cy=\"35\" r=\"55\" fill=\"#FFFFFF\" fill-opacity=\"0.16\"/>";
    o += "<circle cx=\"20\" cy=\"170\" r=\"60\" fill=\"#FFFFFF\" fill-opacity=\"0.10\"/>";
    if (bg == 4) {      // Night: stars
        const int st[][3] = {{30, 30, 2}, {60, 18, 1}, {150, 24, 2}, {176, 70, 1}, {24, 90, 1}, {170, 120, 2}, {44, 60, 1}};
        for (const auto &p : st)
            o += QString("<circle cx=\"%1\" cy=\"%2\" r=\"%3\" fill=\"#FFFFFF\" fill-opacity=\"0.85\"/>").arg(p[0]).arg(p[1]).arg(p[2]);
    }
    if (bg == 8) {      // Ocean: waves
        o += "<path d=\"M0 150 Q25 135 50 150 T100 150 T150 150 T200 150 V200 H0Z\" fill=\"#FFFFFF\" fill-opacity=\"0.14\"/>";
    }

    // hair behind the head
    if (style == 2)
        o += "<path d=\"M56 90 C44 38 78 26 100 26 C124 26 156 38 144 90 L152 156 L48 156 Z\" fill=\"" + hair + "\"/>";
    if (style == 4)
        o += "<circle cx=\"100\" cy=\"66\" r=\"54\" fill=\"" + hair + "\"/>";
    if (style == 7)
        o += "<path d=\"M136 64 C176 64 178 134 140 138 C152 116 150 92 134 80 Z\" fill=\"" + hair + "\"/>";

    // shoulders, collar, neck
    o += "<path d=\"M14 200 C14 150 56 136 100 136 C144 136 186 150 186 200 Z\" fill=\"" + outfit + "\"/>";
    o += "<path d=\"M82 138 L100 162 L118 138\" fill=\"none\" stroke=\"#FFFFFF\" stroke-opacity=\"0.55\" stroke-width=\"4\" stroke-linecap=\"round\" stroke-linejoin=\"round\"/>";
    o += "<rect x=\"87\" y=\"108\" width=\"26\" height=\"36\" rx=\"11\" fill=\"" + shade + "\"/>";

    // ears + head
    o += "<ellipse cx=\"62\" cy=\"94\" rx=\"7\" ry=\"10\" fill=\"" + skinC + "\"/>";
    o += "<ellipse cx=\"138\" cy=\"94\" rx=\"7\" ry=\"10\" fill=\"" + skinC + "\"/>";
    o += "<ellipse cx=\"100\" cy=\"90\" rx=\"38\" ry=\"44\" fill=\"" + skinC + "\"/>";

    // hair in front
    switch (style) {
    case 0: o += "<path d=\"M61 82 C58 48 84 38 100 38 C118 38 142 48 139 82 C130 64 114 58 100 58 C86 58 70 64 61 82 Z\" fill=\"" + hair + "\"/>"; break;
    case 1: o += "<path d=\"M63 76 C66 52 84 46 100 46 C116 46 134 52 137 76 C124 64 76 64 63 76 Z\" fill=\"" + hair + "\"/>"; break;
    case 2: o += "<path d=\"M61 82 C68 50 132 50 139 82 C124 66 76 66 61 82 Z\" fill=\"" + hair + "\"/>"; break;
    case 3: o += "<circle cx=\"100\" cy=\"30\" r=\"17\" fill=\"" + hair + "\"/><path d=\"M61 82 C58 48 84 40 100 40 C118 40 142 48 139 82 C130 64 114 58 100 58 C86 58 70 64 61 82 Z\" fill=\"" + hair + "\"/>"; break;
    case 4: o += "<path d=\"M62 80 C64 56 82 52 100 52 C118 52 136 56 138 80 C128 68 72 68 62 80 Z\" fill=\"" + hair + "\"/>"; break;
    case 5: o += "<path d=\"M60 88 C54 46 88 32 108 34 C134 36 146 58 140 88 C134 70 122 62 96 62 C80 62 66 72 60 88 Z\" fill=\"" + hair + "\"/>"; break;
    case 7: o += "<path d=\"M61 82 C58 48 84 38 100 38 C118 38 142 48 139 82 C130 64 114 58 100 58 C86 58 70 64 61 82 Z\" fill=\"" + hair + "\"/>"; break;
    default: break;     // bald
    }

    // face
    o += "<path d=\"M76 80 Q86 74 95 79\" stroke=\"" + hairDark + "\" stroke-width=\"3.2\" fill=\"none\" stroke-linecap=\"round\"/>";
    o += "<path d=\"M105 79 Q114 74 124 80\" stroke=\"" + hairDark + "\" stroke-width=\"3.2\" fill=\"none\" stroke-linecap=\"round\"/>";
    o += "<ellipse cx=\"86\" cy=\"92\" rx=\"4.2\" ry=\"5.2\" fill=\"#262626\"/><ellipse cx=\"114\" cy=\"92\" rx=\"4.2\" ry=\"5.2\" fill=\"#262626\"/>";
    o += "<circle cx=\"87.4\" cy=\"90.2\" r=\"1.4\" fill=\"#FFFFFF\"/><circle cx=\"115.4\" cy=\"90.2\" r=\"1.4\" fill=\"#FFFFFF\"/>";
    o += "<path d=\"M100 96 Q95 107 101 109\" stroke=\"" + shade + "\" stroke-width=\"2.6\" fill=\"none\" stroke-linecap=\"round\"/>";
    o += "<path d=\"M88 115 Q100 125 112 115\" stroke=\"#8A3B2E\" stroke-width=\"3.6\" fill=\"none\" stroke-linecap=\"round\"/>";
    o += "<circle cx=\"77\" cy=\"106\" r=\"6\" fill=\"#FF6B6B\" fill-opacity=\"0.22\"/><circle cx=\"123\" cy=\"106\" r=\"6\" fill=\"#FF6B6B\" fill-opacity=\"0.22\"/>";

    // accessories
    if (acc == 1)
        o += "<g fill=\"none\" stroke=\"#262626\" stroke-width=\"3\"><circle cx=\"86\" cy=\"92\" r=\"12\"/><circle cx=\"114\" cy=\"92\" r=\"12\"/><path d=\"M98 92 H102\"/><path d=\"M74 92 L64 88\"/><path d=\"M126 92 L136 88\"/></g>";
    if (acc == 2)
        o += "<g fill=\"#1B1B1B\"><rect x=\"72\" y=\"82\" width=\"26\" height=\"18\" rx=\"7\"/><rect x=\"102\" y=\"82\" width=\"26\" height=\"18\" rx=\"7\"/><rect x=\"96\" y=\"88\" width=\"8\" height=\"3\"/></g>";
    if (acc == 3)
        o += "<circle cx=\"62\" cy=\"108\" r=\"4.5\" fill=\"#F1C21B\"/><circle cx=\"138\" cy=\"108\" r=\"4.5\" fill=\"#F1C21B\"/>";
    if (acc == 4)
        o += "<path d=\"M63 72 Q100 52 137 72\" fill=\"none\" stroke=\"" + outfit + "\" stroke-width=\"8\" stroke-linecap=\"round\"/>";

    o += "</g></svg>";
    return o;
}

QPixmap Avatar::pixmap(const AvatarSpec &spec, int size, const QString &initials)
{
    QPixmap src;
    if (!spec.photoPath.isEmpty() && QFileInfo::exists(spec.photoPath))
        src.load(spec.photoPath);
    if (src.isNull())
        src.loadFromData(svg(spec).toUtf8(), "SVG");

    QPixmap out(size, size);
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    QPainterPath clip;
    clip.addEllipse(QRectF(0, 0, size, size));
    p.setClipPath(clip);

    if (!src.isNull()) {
        // "cover" crop to a square
        const int side = qMin(src.width(), src.height());
        const QRect crop((src.width() - side) / 2, (src.height() - side) / 2, side, side);
        p.drawPixmap(QRect(0, 0, size, size), src, crop);
    } else {
        // SVG image plugin unavailable: coloured disc with initials
        p.fillRect(QRect(0, 0, size, size), QColor(kBgB[clampIdx(spec.background, arrCount(kBgB))]));
        p.setPen(Qt::white);
        QFont f = p.font();
        f.setPixelSize(size / 2);
        f.setBold(true);
        p.setFont(f);
        p.drawText(QRect(0, 0, size, size), Qt::AlignCenter, initials.left(2).toUpper());
    }
    return out;
}

// ---------------------------------------------------------------------------
// Picker dialog
// ---------------------------------------------------------------------------
AvatarDialog::AvatarDialog(const QString &user, QWidget *parent)
    : QDialog(parent), m_user(user), m_spec(Avatar::load(user))
{
    setWindowTitle(tr("Customize avatar"));
    setProperty("ims_managed", true);
    setModal(true);
    setMinimumWidth(560);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 22, 24, 20);
    root->setSpacing(12);

    auto *title = new QLabel(tr("Your avatar"), this);
    title->setProperty("role", "title");
    root->addWidget(title);
    auto *sub = new QLabel(tr("Pick a look, shuffle until you like it, or upload your own photo."), this);
    sub->setProperty("role", "muted");
    root->addWidget(sub);

    auto *body = new QHBoxLayout;
    body->setSpacing(24);
    m_preview = new QLabel(this);
    m_preview->setFixedSize(180, 180);
    m_preview->setAlignment(Qt::AlignCenter);
    body->addWidget(m_preview, 0, Qt::AlignTop);

    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(8);
    auto addRow = [&](int row, const QString &label, QComboBox *&box, const QStringList &items) {
        auto *l = new QLabel(label, this);
        l->setProperty("role", "muted");
        box = new QComboBox(this);
        box->addItems(items);
        grid->addWidget(l, row, 0);
        grid->addWidget(box, row, 1);
        connect(box, &QComboBox::currentIndexChanged, this, [this]() {
            if (m_syncing)
                return;
            m_spec.hair = m_hair->currentIndex();
            m_spec.hairColor = m_hairColor->currentIndex();
            m_spec.skin = m_skin->currentIndex();
            m_spec.outfit = m_outfit->currentIndex();
            m_spec.background = m_background->currentIndex();
            m_spec.accessory = m_accessory->currentIndex();
            m_spec.photoPath.clear();          // choosing a look replaces an uploaded photo
            updatePreview();
        });
    };
    addRow(0, tr("Hair style"),  m_hair,       Avatar::hairNames());
    addRow(1, tr("Hair colour"), m_hairColor,  Avatar::hairColorNames());
    addRow(2, tr("Skin tone"),   m_skin,       Avatar::skinNames());
    addRow(3, tr("Outfit"),      m_outfit,     Avatar::outfitNames());
    addRow(4, tr("Background"),  m_background, Avatar::backgroundNames());
    addRow(5, tr("Accessory"),   m_accessory,  Avatar::accessoryNames());
    grid->setColumnStretch(1, 1);
    body->addLayout(grid, 1);
    root->addLayout(body);

    auto *row = new QHBoxLayout;
    auto *shuffle = new QPushButton(tr("Shuffle"), this);
    auto *upload = new QPushButton(tr("Upload photo..."), this);
    auto *cancel = new QPushButton(tr("Cancel"), this);
    auto *save = new QPushButton(tr("Save avatar"), this);
    save->setProperty("role", "primary");
    for (QPushButton *b : {shuffle, upload, cancel, save})
        b->setCursor(Qt::PointingHandCursor);
    row->addWidget(shuffle);
    row->addWidget(upload);
    row->addStretch(1);
    row->addWidget(cancel);
    row->addWidget(save);
    root->addSpacing(6);
    root->addLayout(row);

    connect(shuffle, &QPushButton::clicked, this, [this]() {
        m_spec = Avatar::randomSpec();
        syncCombos();
        updatePreview();
    });
    connect(upload, &QPushButton::clicked, this, [this]() {
        const QString f = QFileDialog::getOpenFileName(this, tr("Choose a photo"), QString(),
                                                       tr("Images (*.png *.jpg *.jpeg *.bmp *.webp *.svg)"));
        if (!f.isEmpty()) {
            m_spec.photoPath = f;
            updatePreview();
        }
    });
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(save, &QPushButton::clicked, this, [this]() {
        Avatar::save(m_user, m_spec);
        accept();
    });

    syncCombos();
    updatePreview();
}

void AvatarDialog::syncCombos()
{
    m_syncing = true;
    m_hair->setCurrentIndex(m_spec.hair);
    m_hairColor->setCurrentIndex(m_spec.hairColor);
    m_skin->setCurrentIndex(m_spec.skin);
    m_outfit->setCurrentIndex(m_spec.outfit);
    m_background->setCurrentIndex(m_spec.background);
    m_accessory->setCurrentIndex(m_spec.accessory);
    m_syncing = false;
}

void AvatarDialog::updatePreview()
{
    m_preview->setPixmap(Avatar::pixmap(m_spec, 180, m_user));
}
