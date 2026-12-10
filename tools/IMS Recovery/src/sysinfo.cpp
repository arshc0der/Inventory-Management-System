#include "sysinfo.h"

#include <QCryptographicHash>
#include <QHostAddress>
#include <QNetworkInterface>
#include <QStringList>
#include <QSysInfo>

SystemInfo systemInfo()
{
    SystemInfo info;
    info.osUser = qEnvironmentVariable("USERNAME");
    if (info.osUser.isEmpty())
        info.osUser = qEnvironmentVariable("USER");
    const QString domain = qEnvironmentVariable("USERDOMAIN");
    if (!domain.isEmpty())
        info.osUser = domain + "\\" + info.osUser;
    info.computer = QSysInfo::machineHostName();
    info.system = QSysInfo::prettyProductName() + ", kernel " + QSysInfo::kernelVersion()
                  + ", " + QSysInfo::currentCpuArchitecture();

    QStringList ips, macs;
    const auto interfaces = QNetworkInterface::allInterfaces();
    for (const QNetworkInterface &net : interfaces) {
        const auto flags = net.flags();
        if (!(flags & QNetworkInterface::IsUp) || (flags & QNetworkInterface::IsLoopBack))
            continue;
        const auto entries = net.addressEntries();
        for (const QNetworkAddressEntry &entry : entries)
            if (entry.ip().protocol() == QAbstractSocket::IPv4Protocol)
                ips << entry.ip().toString();
        if (!net.hardwareAddress().isEmpty())
            macs << net.hardwareAddress();
    }
    info.ip = ips.join(", ");
    info.mac = macs.join(", ");

    // Only a hash of the machine identifier is kept.
    const QByteArray id = QSysInfo::machineUniqueId();
    if (!id.isEmpty())
        info.machineId = QString::fromLatin1(
            QCryptographicHash::hash(id, QCryptographicHash::Sha256).toHex().left(16));
    return info;
}

QString SystemInfo::summary() const
{
    return QString("User: %1 | Computer: %2 | System: %3 | IP: %4 | MAC: %5 | Machine ID: %6")
        .arg(osUser, computer, system, ip, mac, machineId);
}
