#ifndef IMS_WHATSNEW_H
#define IMS_WHATSNEW_H

class QWidget;

namespace WhatsNew {
void showIfNew(QWidget *parent);   // once after each update
void show(QWidget *parent);        // on demand (Reports > About)
}

#endif // IMS_WHATSNEW_H
