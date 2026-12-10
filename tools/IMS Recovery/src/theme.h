#pragma once
#include <QApplication>
#include <QColor>
#include <QPalette>
#include <QString>

// IBM Carbon colours, light (White / Gray 10) and dark (Gray 100).
inline void applyTheme(bool dark)
{
    const QString bg        = dark ? "#161616" : "#f4f4f4";
    const QString layer     = dark ? "#262626" : "#ffffff";
    const QString field     = dark ? "#393939" : "#f4f4f4";
    const QString border    = dark ? "#393939" : "#e0e0e0";
    const QString strong    = dark ? "#6f6f6f" : "#8d8d8d";
    const QString text      = dark ? "#f4f4f4" : "#161616";
    const QString muted     = dark ? "#c6c6c6" : "#525252";
    const QString link      = dark ? "#78a9ff" : "#0f62fe";
    const QString selected  = dark ? "#393939" : "#d0e2ff";
    const QString okBg      = dark ? "#044317" : "#defbe6";
    const QString okText    = dark ? "#6fdc8c" : "#198038";

    QPalette p;
    p.setColor(QPalette::Window, QColor(bg));
    p.setColor(QPalette::WindowText, QColor(text));
    p.setColor(QPalette::Base, QColor(layer));
    p.setColor(QPalette::AlternateBase, QColor(field));
    p.setColor(QPalette::Text, QColor(text));
    p.setColor(QPalette::Button, QColor(layer));
    p.setColor(QPalette::ButtonText, QColor(text));
    p.setColor(QPalette::Highlight, QColor("#0f62fe"));
    p.setColor(QPalette::HighlightedText, QColor("#ffffff"));
    p.setColor(QPalette::PlaceholderText, QColor(strong));
    qApp->setPalette(p);

    QString css = R"(
        QWidget { font-family: "IBM Plex Sans", "Segoe UI", sans-serif; font-size: 14px; color: %TEXT%; }
        QMainWindow, QDialog, QStackedWidget > QWidget { background: %BG%; }
        QLabel { background: transparent; }
        QLabel#title { font-size: 22px; font-weight: 600; }
        QLabel#section { font-size: 16px; font-weight: 600; }
        QLabel#muted { color: %MUTED%; }
        QLabel#chip { background: %OKBG%; color: %OKTEXT%; border-radius: 12px; padding: 5px 14px; font-weight: 600; }

        QFrame#card, QFrame#sidebar, QFrame#topbar { background: %LAYER%; border: 1px solid %BORDER%; }

        QFrame#hero { background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                      stop:0 #0f62fe, stop:0.55 #0043ce, stop:1 #001d6c); border: none; }
        QFrame#hero QLabel { color: #ffffff; }
        QLabel#heroBrand { font-weight: 700; }
        QLabel#heroTitle { font-size: 28px; font-weight: 600; }

        QLineEdit, QComboBox { background: %FIELD%; border: none; border-bottom: 1px solid %STRONG%;
                               padding: 8px 10px; min-height: 22px; }
        QLineEdit:focus, QComboBox:focus { border: 2px solid #0f62fe; padding: 7px 8px; }
        QComboBox QAbstractItemView { background: %LAYER%; selection-background-color: #0f62fe; }

        QPushButton { background: transparent; color: %LINK%; border: 1px solid %LINK%; padding: 9px 18px; }
        QPushButton:hover { background: %SELECTED%; }
        QPushButton:focus { border: 2px solid %LINK%; padding: 8px 17px; }
        QPushButton[kind="primary"] { background: #0f62fe; color: #ffffff; border: 1px solid #0f62fe; }
        QPushButton[kind="primary"]:hover { background: #0050e6; }
        QPushButton[kind="danger"] { background: #da1e28; color: #ffffff; border: 1px solid #da1e28; }
        QPushButton[kind="danger"]:hover { background: #b81921; }
        QPushButton:disabled, QPushButton[kind="primary"]:disabled, QPushButton[kind="danger"]:disabled
            { background: %FIELD%; color: %STRONG%; border: 1px solid %FIELD%; }
        QPushButton[kind="nav"] { color: %TEXT%; border: none; border-left: 4px solid transparent;
                                  text-align: left; padding: 12px 16px; }
        QPushButton[kind="nav"]:hover { background: %FIELD%; }
        QPushButton[kind="nav"]:checked { background: %SELECTED%; border-left: 4px solid #0f62fe; font-weight: 600; }

        QTableWidget { background: %LAYER%; alternate-background-color: %BG%; border: 1px solid %BORDER%;
                       gridline-color: %BORDER%; selection-background-color: %SELECTED%; selection-color: %TEXT%; }
        QHeaderView::section { background: %FIELD%; border: none; padding: 8px; font-weight: 600; }
    )";

    css.replace("%BG%", bg).replace("%LAYER%", layer).replace("%FIELD%", field)
       .replace("%BORDER%", border).replace("%STRONG%", strong).replace("%TEXT%", text)
       .replace("%MUTED%", muted).replace("%LINK%", link).replace("%SELECTED%", selected)
       .replace("%OKBG%", okBg).replace("%OKTEXT%", okText);
    qApp->setStyleSheet(css);
}
