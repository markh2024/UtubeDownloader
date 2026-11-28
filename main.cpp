#include "mainwindow.h"

#include <QApplication>
#include <QColor>
#include <QPalette>
#include <QStyleFactory>

namespace {

void applyDarkTheme(QApplication &app)
{
    // Fusion respects palettes fully on every platform, so the dark theme
    // looks the same on Linux, Windows and macOS.
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    const QColor window(30, 30, 34);
    const QColor base(22, 22, 26);
    const QColor alt(38, 38, 43);
    const QColor text(228, 228, 232);
    const QColor disabled(120, 120, 128);
    const QColor accent(61, 139, 253);

    QPalette p;
    p.setColor(QPalette::Window, window);
    p.setColor(QPalette::WindowText, text);
    p.setColor(QPalette::Base, base);
    p.setColor(QPalette::AlternateBase, alt);
    p.setColor(QPalette::ToolTipBase, alt);
    p.setColor(QPalette::ToolTipText, text);
    p.setColor(QPalette::Text, text);
    p.setColor(QPalette::PlaceholderText, disabled);
    p.setColor(QPalette::Button, alt);
    p.setColor(QPalette::ButtonText, text);
    p.setColor(QPalette::BrightText, Qt::red);
    p.setColor(QPalette::Link, accent);
    p.setColor(QPalette::Highlight, accent);
    p.setColor(QPalette::HighlightedText, Qt::white);

    p.setColor(QPalette::Disabled, QPalette::WindowText, disabled);
    p.setColor(QPalette::Disabled, QPalette::Text, disabled);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, disabled);
    p.setColor(QPalette::Disabled, QPalette::Highlight, QColor(70, 70, 78));
    p.setColor(QPalette::Disabled, QPalette::HighlightedText, disabled);

    app.setPalette(p);

    app.setStyleSheet(QStringLiteral(R"(
        QToolTip {
            color: #e4e4e8;
            background-color: #26262b;
            border: 1px solid #3a3a42;
            padding: 4px;
        }

        QMainWindow, QWidget#centralwidget {
            background-color: #1e1e22;
        }

        QLabel {
            color: #e4e4e8;
        }
        QLabel#lblDownloadFormat {
            color: #8ab4ff;
            font-weight: bold;
        }
        QLabel#lblDependencyStatus {
            color: #a0a0aa;
        }

        QLineEdit, QPlainTextEdit {
            background-color: #16161a;
            color: #e4e4e8;
            border: 1px solid #3a3a42;
            border-radius: 5px;
            padding: 4px 6px;
            selection-background-color: #3d8bfd;
        }
        QLineEdit:focus, QPlainTextEdit:focus {
            border: 1px solid #3d8bfd;
        }
        QLineEdit:disabled {
            color: #78787f;
            background-color: #1a1a1e;
        }
        QPlainTextEdit {
            font-family: "DejaVu Sans Mono", "Consolas", "Menlo", monospace;
            font-size: 9pt;
        }

        QGroupBox {
            border: 1px solid #3a3a42;
            border-radius: 6px;
            margin-top: 10px;
            padding-top: 8px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 4px;
            color: #a0a0aa;
        }

        QPushButton {
            background-color: #2b2b31;
            color: #e4e4e8;
            border: 1px solid #3a3a42;
            border-radius: 5px;
            padding: 6px 14px;
        }
        QPushButton:hover {
            background-color: #35353c;
            border-color: #4a4a54;
        }
        QPushButton:pressed {
            background-color: #232328;
        }
        QPushButton:disabled {
            background-color: #232327;
            color: #6a6a72;
            border-color: #2e2e34;
        }

        QPushButton#btnDownLoad {
            background-color: #2563eb;
            border-color: #2563eb;
            color: #ffffff;
            font-weight: bold;
        }
        QPushButton#btnDownLoad:hover {
            background-color: #3b75f0;
        }
        QPushButton#btnDownLoad:pressed {
            background-color: #1d4fc4;
        }
        QPushButton#btnDownLoad:disabled {
            background-color: #232a3d;
            border-color: #232a3d;
            color: #6a7390;
        }

        QPushButton#btnCancel {
            background-color: #3a2326;
            border-color: #6b2f36;
            color: #ffb4b4;
        }
        QPushButton#btnCancel:hover {
            background-color: #4a2a2e;
        }
        QPushButton#btnCancel:disabled {
            background-color: #232327;
            border-color: #2e2e34;
            color: #6a6a72;
        }

        QProgressBar {
            background-color: #16161a;
            border: 1px solid #3a3a42;
            border-radius: 5px;
            text-align: center;
            color: #e4e4e8;
            min-height: 20px;
        }
        QProgressBar::chunk {
            background-color: #2563eb;
            border-radius: 4px;
        }

        QMenuBar {
            background-color: #26262b;
            color: #e4e4e8;
        }
        QMenuBar::item {
            padding: 6px 12px;
            background: transparent;
        }
        QMenuBar::item:selected {
            background-color: #35353c;
        }
        QMenu {
            background-color: #26262b;
            color: #e4e4e8;
            border: 1px solid #3a3a42;
            padding: 4px;
        }
        QMenu::item {
            padding: 6px 24px 6px 24px;
            border-radius: 4px;
        }
        QMenu::item:selected {
            background-color: #2563eb;
            color: #ffffff;
        }
        QMenu::separator {
            height: 1px;
            background: #3a3a42;
            margin: 4px 8px;
        }

        QStatusBar {
            background-color: #26262b;
            color: #a0a0aa;
        }

        QScrollBar:vertical {
            background: #16161a;
            width: 12px;
            margin: 0;
        }
        QScrollBar::handle:vertical {
            background: #3a3a42;
            border-radius: 5px;
            min-height: 24px;
        }
        QScrollBar::handle:vertical:hover {
            background: #4a4a54;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0;
        }
        QScrollBar:horizontal {
            background: #16161a;
            height: 12px;
            margin: 0;
        }
        QScrollBar::handle:horizontal {
            background: #3a3a42;
            border-radius: 5px;
            min-width: 24px;
        }
        QScrollBar::handle:horizontal:hover {
            background: #4a4a54;
        }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            width: 0;
        }
    )"));
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName(QStringLiteral("UTube_DownLoader"));

    applyDarkTheme(a);

    MainWindow w;
    w.show();
    return QApplication::exec();
}
