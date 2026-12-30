#pragma once
#include <QString>

// Control the app’s look in one place(colors, borders, fonts).
inline QString appStyleSheet() {
    return R"(
        QWidget {
            background-color: #0e0e10; 
            color: #e6e6e6; 
            font-size: 14px;
        }
        QListWidget { 
            background-color: #121214; 
            border: none; 
            border-right: 1px solid #222226; 
            padding: 8px; 
            outline: 0;
            font-size: 13px;
        }
        QListWidget::item { 
            padding: 8px 10px;
            border-radius: 6px; 
        }
        QListWidget::item:selected { 
            background-color: #1f2a24; 
            color: #3ecf8e; 
        }
        QListWidget::item:hover:!selected { 
            background-color: #1a1a1d; 
        }
        QPlainTextEdit { 
            font-family: Consolas, "Cascadia Mono", "Courier New", monospace;
            font-size: 15px;
            background-color: #0a0a0b; 
            border: 1px solid #222226; 
            border-radius: 8px; 
            padding: 8px; 
        }
        QLabel#prompt {
            color: #3ecf8e;
            font-family: Consolas, "Courier New", monospace;
            font-weight: bold;
        }
        QLabel#pageTitle {
            font-size: 18px;
            font-weight: 600;
        }    
        QLineEdit, 
        QSpinBox, 
        QComboBox { 
            background-color: #151517; 
            border: 1px solid #2a2a2e; 
            border-radius: 6px; 
            padding: 6px 8px; 
        }
        QLineEdit:focus, 
        QSpinBox:focus, 
        QComboBox:focus { 
            border: 1px solid #3ecf8e; 
        }
        QPushButton { 
            background-color: #1a1a1d; 
            border: 1px solid #2a2a2e; 
            border-radius: 6px; 
            padding: 6px 14px; 
        }
        QPushButton:hover { 
            background-color: #232327; 
        }
        QPushButton:pressed { 
            background-color: #2c2c31; 
        }
        QTableWidget { 
            background-color: #0a0a0b; 
            gridline-color: #222226; 
            border: 1px solid #222226; 
        }
        QHeaderView::section { 
            background-color: #151517; 
            color: #a0a0a8; 
            border: 1px solid #222226; 
            padding: 4px; 
        }
        QComboBox QAbstractItemView { 
            background-color: #151517; 
            selection-background-color: #1f2a24; 
        }    
                    QLabel { background-color: transparent; }
        QFrame#leftPanel {
            background-color: #121214;
            border-right: 1px solid #222226;
        }
        QLabel#appName {
            font-size: 18px;
            font-weight: 700;
        }
        QLabel#appVersion {
            color: #6b6b73;
            font-size: 12px;
        }
        QPushButton#sideButton {
            background-color: transparent;
            border: none;
            text-align: left;
            padding: 8px 12px;
            color: #a0a0a8;
        }
        QPushButton#sideButton:hover {
            background-color: #1a1a1d;
            color: #e6e6e6;
        }
                    QFrame#card {
            background-color: #0c0c0c;
            border: none;
            border-radius: 0;
        }
        QFrame#cardHeader {
            background-color: transparent;
            border: none;
            border-bottom: 1px solid #222226;
        }
        QFrame#cardFooter {
            background-color: transparent;
            border: none;
            border-top: none;
        }
        QFrame#card QPlainTextEdit {
            background-color: transparent;
            border: none;
            border-radius: 0;
            padding: 16px 24px;
        }
        QPushButton#flatButton {
            background-color: transparent;
            border: none;
            color: #a0a0a8;
            padding: 6px 10px;
        }
        QPushButton#flatButton:hover {
            background-color: #1a1a1d;
            color: #e6e6e6;
        }
                    QLineEdit#terminalInput {
            background-color: transparent;
            border: none;
            padding: 6px 4px;
            font-family: Consolas, "Cascadia Mono", "Courier New", monospace;
            font-size: 15px;
            color: #f2f2f2;
        }
        QLineEdit#terminalInput:focus {
            border: none;
        }
        QPushButton#runButton {
            background-color: transparent;
            border: none;
            color: #3ecf8e;
            font-weight: 600;
            padding: 6px 12px;
        }
        QPushButton#runButton:hover {
            background-color: #1f2a24;
        }
        QScrollBar:vertical {
            background: transparent;
            width: 10px;
            margin: 2px;
        }
        QScrollBar::handle:vertical {
            background: #2a2a2e;
            border-radius: 4px;
            min-height: 30px;
        }
        QScrollBar::handle:vertical:hover {
            background: #3a3a40;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
            background: transparent;
        }
                    QFrame#divider {
            background-color: #222226;
            border: none;
        }
        QLabel#sectionLabel {
            color: #6b6b73;
            font-size: 11px;
            font-weight: 600;
        }
        QFrame#tabBar { 
            background-color: #2b2b2b; 
            border: none;
        }
        QFrame#tab {
            background-color: transparent;
            border: none;
            border-top-left-radius: 8px;
            border-top-right-radius: 8px;
        }
        QFrame#tab[active="true"] {
            background-color: #0c0c0c;
        }
        QPushButton#tabTitle {
            background-color: transparent;
            border: none;
            text-align: left;
            padding: 2px 4px;
            color: #a0a0a8;
        }
        QFrame#tab[active="true"] QPushButton#tabTitle {
            color: #e6e6e6;
        }
        QStackedWidget#sessions {
            background-color: #0c0c0c;
            border: none;
        }
        QPushButton#tabButton {
            background-color: transparent;
            border: none;
            border-radius: 4px;
            padding: 2px 8px;
            color: #cfcfcf;
        }
        QPushButton#tabButton:hover { 
            background-color: #3a3a3a; 
        }
        QMenu { 
            background-color: #1a1a1d; 
            border: 1px solid #2a2a2e; 
            padding: 4px; 
        }
        QMenu::item { 
            padding: 6px 20px 6px 8px; 
        }
        QMenu::item:selected { 
            background-color: #2c2c31; 
        }
    )";
}