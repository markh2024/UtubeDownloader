/********************************************************************************
** Form generated from reading UI file 'mainwindow.ui'
**
** Created by: Qt User Interface Compiler version 6.12.0
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_MAINWINDOW_H
#define UI_MAINWINDOW_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QRadioButton>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_MainWindow
{
public:
    QWidget *centralwidget;
    QVBoxLayout *mainLayout;
    QGridLayout *inputGrid;
    QLabel *labelURL;
    QLineEdit *URLLineEdit;
    QPushButton *btnBrowseNet;
    QLabel *lblPath;
    QLineEdit *line_EditPath;
    QPushButton *btnOpenFolder;
    QGroupBox *RadioGroupBox;
    QHBoxLayout *radioLayout;
    QRadioButton *radioSingle;
    QRadioButton *radioMulti;
    QHBoxLayout *actionRow;
    QPushButton *btnDownLoad;
    QLabel *lblDownloadFormat;
    QPushButton *btnCancel;
    QProgressBar *downloadStatus;
    QLabel *lblDependencyStatus;
    QPlainTextEdit *logTextEdit;
    QMenuBar *menubar;
    QStatusBar *statusbar;

    void setupUi(QMainWindow *MainWindow)
    {
        if (MainWindow->objectName().isEmpty())
            MainWindow->setObjectName("MainWindow");
        MainWindow->resize(680, 540);
        MainWindow->setMinimumSize(QSize(600, 480));
        centralwidget = new QWidget(MainWindow);
        centralwidget->setObjectName("centralwidget");
        mainLayout = new QVBoxLayout(centralwidget);
        mainLayout->setSpacing(12);
        mainLayout->setObjectName("mainLayout");
        mainLayout->setContentsMargins(16, 16, 16, 12);
        inputGrid = new QGridLayout();
        inputGrid->setObjectName("inputGrid");
        inputGrid->setHorizontalSpacing(10);
        inputGrid->setVerticalSpacing(10);
        labelURL = new QLabel(centralwidget);
        labelURL->setObjectName("labelURL");

        inputGrid->addWidget(labelURL, 0, 0, 1, 1);

        URLLineEdit = new QLineEdit(centralwidget);
        URLLineEdit->setObjectName("URLLineEdit");
        URLLineEdit->setMinimumSize(QSize(0, 32));

        inputGrid->addWidget(URLLineEdit, 0, 1, 1, 1);

        btnBrowseNet = new QPushButton(centralwidget);
        btnBrowseNet->setObjectName("btnBrowseNet");
        btnBrowseNet->setMinimumSize(QSize(130, 32));

        inputGrid->addWidget(btnBrowseNet, 0, 2, 1, 1);

        lblPath = new QLabel(centralwidget);
        lblPath->setObjectName("lblPath");

        inputGrid->addWidget(lblPath, 1, 0, 1, 1);

        line_EditPath = new QLineEdit(centralwidget);
        line_EditPath->setObjectName("line_EditPath");
        line_EditPath->setMinimumSize(QSize(0, 32));

        inputGrid->addWidget(line_EditPath, 1, 1, 1, 1);

        btnOpenFolder = new QPushButton(centralwidget);
        btnOpenFolder->setObjectName("btnOpenFolder");
        btnOpenFolder->setMinimumSize(QSize(130, 32));

        inputGrid->addWidget(btnOpenFolder, 1, 2, 1, 1);


        mainLayout->addLayout(inputGrid);

        RadioGroupBox = new QGroupBox(centralwidget);
        RadioGroupBox->setObjectName("RadioGroupBox");
        radioLayout = new QHBoxLayout(RadioGroupBox);
        radioLayout->setObjectName("radioLayout");
        radioLayout->setContentsMargins(20, 14, 20, 10);
        radioSingle = new QRadioButton(RadioGroupBox);
        radioSingle->setObjectName("radioSingle");
        radioSingle->setChecked(true);

        radioLayout->addWidget(radioSingle);

        radioMulti = new QRadioButton(RadioGroupBox);
        radioMulti->setObjectName("radioMulti");

        radioLayout->addWidget(radioMulti);


        mainLayout->addWidget(RadioGroupBox);

        actionRow = new QHBoxLayout();
        actionRow->setSpacing(10);
        actionRow->setObjectName("actionRow");
        btnDownLoad = new QPushButton(centralwidget);
        btnDownLoad->setObjectName("btnDownLoad");
        btnDownLoad->setMinimumSize(QSize(120, 36));

        actionRow->addWidget(btnDownLoad);

        lblDownloadFormat = new QLabel(centralwidget);
        lblDownloadFormat->setObjectName("lblDownloadFormat");
        lblDownloadFormat->setAlignment(Qt::AlignmentFlag::AlignCenter);

        actionRow->addWidget(lblDownloadFormat);

        btnCancel = new QPushButton(centralwidget);
        btnCancel->setObjectName("btnCancel");
        btnCancel->setMinimumSize(QSize(120, 36));

        actionRow->addWidget(btnCancel);


        mainLayout->addLayout(actionRow);

        downloadStatus = new QProgressBar(centralwidget);
        downloadStatus->setObjectName("downloadStatus");
        downloadStatus->setValue(0);

        mainLayout->addWidget(downloadStatus);

        lblDependencyStatus = new QLabel(centralwidget);
        lblDependencyStatus->setObjectName("lblDependencyStatus");

        mainLayout->addWidget(lblDependencyStatus);

        logTextEdit = new QPlainTextEdit(centralwidget);
        logTextEdit->setObjectName("logTextEdit");
        logTextEdit->setReadOnly(true);

        mainLayout->addWidget(logTextEdit);

        MainWindow->setCentralWidget(centralwidget);
        menubar = new QMenuBar(MainWindow);
        menubar->setObjectName("menubar");
        menubar->setGeometry(QRect(0, 0, 680, 30));
        MainWindow->setMenuBar(menubar);
        statusbar = new QStatusBar(MainWindow);
        statusbar->setObjectName("statusbar");
        MainWindow->setStatusBar(statusbar);

        retranslateUi(MainWindow);

        QMetaObject::connectSlotsByName(MainWindow);
    } // setupUi

    void retranslateUi(QMainWindow *MainWindow)
    {
        MainWindow->setWindowTitle(QCoreApplication::translate("MainWindow", "UTube Downloader", nullptr));
        labelURL->setText(QCoreApplication::translate("MainWindow", "Enter URL", nullptr));
        URLLineEdit->setPlaceholderText(QCoreApplication::translate("MainWindow", "Paste a YouTube link (or just copy one)...", nullptr));
        btnBrowseNet->setText(QCoreApplication::translate("MainWindow", "Browse the Net", nullptr));
        lblPath->setText(QCoreApplication::translate("MainWindow", "Save to folder", nullptr));
        line_EditPath->setPlaceholderText(QCoreApplication::translate("MainWindow", "Destination folder...", nullptr));
        btnOpenFolder->setText(QCoreApplication::translate("MainWindow", "Choose Folder", nullptr));
        RadioGroupBox->setTitle(QCoreApplication::translate("MainWindow", "Single Track or Multiple Tracks", nullptr));
        radioSingle->setText(QCoreApplication::translate("MainWindow", "Single Track", nullptr));
        radioMulti->setText(QCoreApplication::translate("MainWindow", "Multi Track (playlist)", nullptr));
        btnDownLoad->setText(QCoreApplication::translate("MainWindow", "Start", nullptr));
        lblDownloadFormat->setText(QCoreApplication::translate("MainWindow", "Format: Audio Only > MP3", nullptr));
        btnCancel->setText(QCoreApplication::translate("MainWindow", "Cancel", nullptr));
        lblDependencyStatus->setText(QCoreApplication::translate("MainWindow", "Checking dependencies...", nullptr));
        logTextEdit->setPlaceholderText(QCoreApplication::translate("MainWindow", "Log output will appear here...", nullptr));
    } // retranslateUi

};

namespace Ui {
    class MainWindow: public Ui_MainWindow {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_MAINWINDOW_H
