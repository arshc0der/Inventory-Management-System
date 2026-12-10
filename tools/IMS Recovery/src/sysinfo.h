#pragma once
#include <QString>

struct SystemInfo {
    QString osUser, computer, system, ip, mac, machineId;
    QString summary() const;
};

// Details about this computer, stored with each recorded action. Nothing is sent anywhere.
SystemInfo systemInfo();
