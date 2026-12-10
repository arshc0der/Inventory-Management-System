#pragma once
#include "recoverydb.h"

class QWidget;

// Asks who is using the tool and, when a camera works, takes a photo in front of them.
// Returns false if the person cancels.
bool runCheckIn(QWidget *parent, CheckIn *out);
