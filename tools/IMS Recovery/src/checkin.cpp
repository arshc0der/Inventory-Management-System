#include "checkin.h"

#include <QDateTime>
#include <QDialog>
#include <QDir>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QTimer>
#include <QVBoxLayout>

#ifdef IMS_CAMERA
#include <QCamera>
#include <QCameraDevice>
#include <QImage>
#include <QImageCapture>
#include <QMediaCaptureSession>
#include <QMediaDevices>
#include <QVideoWidget>
#endif

bool runCheckIn(QWidget *parent, CheckIn *out)
{
    QDialog dialog(parent);
    dialog.setWindowTitle("Check-in");
    dialog.resize(520, 520);
    auto *layout = new QVBoxLayout(&dialog);

    auto *intro = new QLabel("Your name, the time, this computer, your changes and a photo "
                             "(if a camera works) are saved on this computer. The administrator "
                             "can see them.");
    intro->setWordWrap(true);
    layout->addWidget(intro);

    auto *name = new QLineEdit;
    name->setPlaceholderText("Your full name (required)");
    auto *reason = new QLineEdit;
    reason->setPlaceholderText("Why are you recovering the account?");
    layout->addWidget(name);
    layout->addWidget(reason);

    auto *status = new QLabel;
    status->setWordWrap(true);
    layout->addWidget(status);

    auto *buttons = new QHBoxLayout;
    auto *cancel = new QPushButton("Cancel");
    auto *skip = new QPushButton("Continue without photo");
    auto *take = new QPushButton("Take photo and continue");
    take->setProperty("kind", "primary");
    take->setVisible(false);
    skip->setVisible(false);
    // Pressing Enter in a text field must not press a button.
    for (QPushButton *b : {cancel, skip, take})
        b->setAutoDefault(false);
    buttons->addWidget(cancel);
    buttons->addStretch();
    buttons->addWidget(skip);
    buttons->addWidget(take);

    QString photoPath;
    QString photoNote = "No camera available.";
    bool hasCamera = false;
    bool ready = false;
    bool cameraFailed = false;

    const auto update = [&] {
        const bool named = !name->text().trimmed().isEmpty();
        take->setEnabled(named && ready);
        skip->setEnabled(named);
        skip->setVisible(!hasCamera || cameraFailed);
    };

#ifdef IMS_CAMERA
    QCamera *camera = nullptr;
    QImageCapture *capture = nullptr;
    const QCameraDevice device = QMediaDevices::defaultVideoInput();
    if (!device.isNull()) {
        hasCamera = true;
        camera = new QCamera(device, &dialog);
        capture = new QImageCapture(&dialog);
        auto *session = new QMediaCaptureSession(&dialog);
        auto *view = new QVideoWidget;
        view->setMinimumHeight(260);
        session->setCamera(camera);
        session->setImageCapture(capture);
        session->setVideoOutput(view);
        layout->addWidget(view, 1);
        take->setVisible(true);
        status->setText("Starting the camera...");

        const auto fail = [&](const QString &why) {
            cameraFailed = true;
            ready = false;
            photoNote = "Camera failed: " + why;
            status->setText("The camera is not working. You can continue without a photo.");
            update();
        };
        QObject::connect(capture, &QImageCapture::readyForCaptureChanged, &dialog, [&](bool value) {
            ready = value;
            if (value)
                status->setText("Camera ready.");
            update();
        });
        QObject::connect(camera, &QCamera::errorOccurred, &dialog,
                         [&, fail](QCamera::Error error, const QString &why) {
                             if (error != QCamera::NoError)
                                 fail(why);
                         });
        QObject::connect(capture, &QImageCapture::errorOccurred, &dialog,
                         [fail](int, QImageCapture::Error, const QString &why) { fail(why); });
        QObject::connect(capture, &QImageCapture::imageCaptured, &dialog,
                         [&, fail](int, const QImage &image) {
            const QString folder = QStandardPaths::writableLocation(
                                       QStandardPaths::AppLocalDataLocation) + "/photos";
            const QString file = folder + "/recovery-"
                + QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss-zzz") + ".jpg";
            if (QDir().mkpath(folder) && image.save(file, "JPG", 85)) {
                photoPath = file;
                photoNote = "Photo taken.";
                dialog.accept();
            } else {
                fail("the photo could not be saved");
            }
        });
        QObject::connect(take, &QPushButton::clicked, &dialog, [&] {
            take->setEnabled(false);
            capture->capture();
        });
        // A camera that never becomes ready must not lock the owner out.
        QTimer::singleShot(8000, &dialog, [&, fail] {
            if (!ready && !cameraFailed)
                fail("it did not start");
        });
        camera->start();
    }
#endif
    if (!hasCamera)
        status->setText("No camera found. You can continue without a photo.");

    layout->addStretch();
    layout->addLayout(buttons);
    QObject::connect(name, &QLineEdit::textChanged, &dialog, [&] { update(); });
    QObject::connect(cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
    QObject::connect(skip, &QPushButton::clicked, &dialog, &QDialog::accept);
    update();

    const bool accepted = dialog.exec() == QDialog::Accepted;
#ifdef IMS_CAMERA
    if (camera) {
        camera->disconnect(&dialog);
        capture->disconnect(&dialog);
        camera->stop();
    }
#endif
    if (!accepted)
        return false;
    *out = CheckIn{name->text().trimmed(), reason->text().trimmed(), photoPath, photoNote};
    return true;
}
