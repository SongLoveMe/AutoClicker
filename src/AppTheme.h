#ifndef APPTHEME_H
#define APPTHEME_H

#include <QApplication>
#include <QStyleFactory>
#include <QPalette>

inline void applyAppTheme(QApplication& app)
{
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    QPalette palette;
    for (auto group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
        const QColor text(group == QPalette::Disabled ? "#657489" : "#233047");
        palette.setColor(group, QPalette::Window, QColor("#eef2f6"));
        palette.setColor(group, QPalette::WindowText, text);
        palette.setColor(group, QPalette::Base, Qt::white);
        palette.setColor(group, QPalette::AlternateBase, QColor("#f5f8fa"));
        palette.setColor(group, QPalette::Text, text);
        palette.setColor(group, QPalette::PlaceholderText, QColor("#657489"));
        palette.setColor(group, QPalette::Button, Qt::white);
        palette.setColor(group, QPalette::ButtonText, text);
        palette.setColor(group, QPalette::Highlight, QColor("#dceff0"));
        palette.setColor(group, QPalette::HighlightedText, QColor("#184c55"));
        palette.setColor(group, QPalette::ToolTipBase, QColor("#233047"));
        palette.setColor(group, QPalette::ToolTipText, Qt::white);
    }
    app.setPalette(palette);
    app.setStyleSheet(QStringLiteral(R"(
        QMainWindow { background: #eef2f6; }
        QWidget { color: #233047; font-family: "Microsoft YaHei UI"; font-size: 9pt; }
        QToolBar { background: #122d3b; border: none; border-bottom: 1px solid #dae2e9; padding: 6px 18px; spacing: 8px; }
        QToolBar::separator { width: 12px; }
        QLabel { background: transparent; }
        QLabel#appTitle { font-size: 21px; font-weight: 600; color: #ffffff; }
        QLabel#appSubtitle { color: #bcd2df; }
        QLabel#muted { color: #526478; }
        QLabel#statusBadge { border-radius: 5px; padding: 6px 10px; background: #edf1f6; color: #52627a; font-weight: 600; }
        QLabel#statusBadge[tone="running"] { background: #e8f0ff; color: #086b77; }
        QLabel#statusBadge[tone="paused"] { background: #fff3da; color: #8b5b00; }
        QLabel#statusBadge[tone="recording"], QLabel#statusBadge[tone="error"] { background: #fff0f2; color: #b42335; }
        QLabel#statusBadge[tone="finished"] { background: #e9f6ed; color: #216e3b; }
        QLabel#summary { color: #384b67; font-weight: 600; }
        QGroupBox { background: #ffffff; border: 1px solid #dae2e9; border-radius: 9px; margin-top: 10px; padding: 8px 12px 8px; font-weight: 600; }
        QGroupBox::title { subcontrol-origin: margin; left: 14px; padding: 0 4px; color: #30435f; }
        QPushButton { background: #ffffff; border: 1px solid #ccd5e2; border-radius: 5px; padding: 5px 10px; min-height: 18px; }
        QPushButton:hover { background: #eff4fb; border-color: #8da7cb; }
        QPushButton:pressed { background: #e2ebf7; }
        QPushButton:focus, QComboBox:focus, QSpinBox:focus, QLineEdit:focus, QTableWidget:focus { border: 1px solid #087f8c; }
        QPushButton:disabled { color: #657489; background: #f4f6f9; border-color: #e0e5ed; }
        QPushButton#primary { color: #ffffff; background: #087f8c; border-color: #087f8c; font-weight: 600; }
        QPushButton#primary:hover { background: #086b77; }
        QPushButton#primary:disabled { background: #d3e3e4; border-color: #c3d9dc; color: #395b60; }
        QPushButton#stop { color: #b42335; }
        QPushButton#stop:disabled { color: #657489; }
        QPushButton:checked { color: #b42335; background: #fff1f2; border-color: #f2a6af; }
        QComboBox, QSpinBox, QLineEdit { color: #233047; background: #ffffff; border: 1px solid #ccd5e2; border-radius: 4px; padding: 4px 7px; min-height: 18px; selection-background-color: #dbeafe; selection-color: #17253c; }
        QSpinBox { padding-right: 21px; }
        QSpinBox::up-button { subcontrol-origin: border; subcontrol-position: top right; width: 17px; border-left: 1px solid #ccd5e2; border-bottom: 1px solid #ccd5e2; }
        QSpinBox::down-button { subcontrol-origin: border; subcontrol-position: bottom right; width: 17px; border-left: 1px solid #ccd5e2; }
        QSpinBox::up-arrow { image: url(:/icons/spin-plus.png); width: 10px; height: 10px; }
        QSpinBox::down-arrow { image: url(:/icons/spin-minus.png); width: 10px; height: 10px; }
        QComboBox:disabled, QSpinBox:disabled, QLineEdit:disabled { background: #f4f6f9; color: #657489; border-color: #e0e5ed; }
        QComboBox QAbstractItemView { background: #ffffff; color: #233047; selection-background-color: #dbeafe; selection-color: #17253c; }
        QCheckBox { spacing: 6px; padding: 3px 0; }
        QTableWidget { background: #ffffff; alternate-background-color: #f8fafc; border: 1px solid #dae2e9; border-radius: 5px; gridline-color: #edf0f5; selection-background-color: #e8f0ff; selection-color: #163e80; }
        QHeaderView::section { background: #f3f6fb; color: #52627a; border: none; border-bottom: 1px solid #dae2e9; padding: 8px 6px; font-weight: 600; }
        QTableWidget::item { padding: 4px; }
        QStatusBar { background: #ffffff; color: #5e6d82; border-top: 1px solid #dae2e9; padding: 3px 10px; }
        QDialog, QMenu { background: #ffffff; color: #233047; }
        QMenu { border: 1px solid #ccd5e2; padding: 4px; }
        QMenu::item { padding: 7px 22px; }
        QMenu::item:selected { background: #dceff0; color: #184c55; }
        QMenu::item:disabled { color: #657489; }
        QAbstractItemView { color: #233047; background: #ffffff; }
        QLineEdit { color: #233047; }
        QCheckBox:disabled, QLabel:disabled { color: #657489; }
        QPushButton#record { background: #e8f5f4; border-color: #acd5d2; color: #17615c; font-weight: 600; }
        QPushButton#record:disabled { background: #f4f6f9; color: #657489; border-color: #e0e5ed; }
        QPushButton#record:checked { background: #fff0ee; color: #a82b32; border-color: #eab8bc; }
        QToolTip { background: #233047; color: #ffffff; border: none; padding: 6px; }
    )"));

}
#endif
