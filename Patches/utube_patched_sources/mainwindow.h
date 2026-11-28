#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QAction>
#include <QMainWindow>
#include <QThread>
#include "DownloadWorker.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class DependencyChecker;
class QMenu;


class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

signals:
    // Emitted to ask a running DownloadWorker to stop; connected with a
    // (necessarily queued, cross-thread) Qt::AutoConnection.
    void cancelDownloadRequested();

private slots:
    void onDependencyLog(const QString &message);
    void onDependencyProgress(int percent);
    void onDependencyFinished(bool success);

    void onBtnDownLoadClicked();
    void onBtnCancelClicked();

    void onDownloadLog(const QString &message);
    void onDownloadProgress(int percent);
    void onDownloadFinished(bool success, const QString &message);

    void onBtnBrowseNetClicked();
    void onBtnOpenFolderClicked();
    void onClipboardChanged();

    void selectDownloadFormat(QAction *action);

private:
    void startDependencyCheck();
    void setDownloadUiRunning(bool running);
    void createDownloadMenu();
    void createCookiesMenu();
    void setupLogArea();
    void createHelpMenu();

    QMenu *m_downloadMenu = nullptr;

    QString m_cookiesBrowser;
    QString m_cookiesFile;
    QString m_customCookieSpec;
    QAction *m_lastCookieAction = nullptr;

    DownloadWorker::DownloadFormat m_downloadFormat =
        DownloadWorker::DownloadFormat::MP3;

private:
    Ui::MainWindow *ui;
    DependencyChecker *m_depChecker = nullptr;

    QThread m_downloadThread;
    DownloadWorker *m_downloadWorker = nullptr;
};
#endif // MAINWINDOW_H
