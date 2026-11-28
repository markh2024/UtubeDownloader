#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "DependencyChecker.h"
#include "DownloadWorker.h"
#include "InfoDialogs.h"

#include <QApplication>
#include <QAction>
#include <QActionGroup>
#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QGuiApplication>
#include <QInputDialog>
#include <QLineEdit>
#include <QMenu>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrl>

namespace {
// The status label and status bar have room for one short line. Anything
// longer (or multi-line, like a yt-dlp error dump) goes in the log only.
QString oneLine(const QString &message, int maxLen = 200)
{
    QString s = message.section(QLatin1Char('\n'), 0, 0).simplified();
    if (s.size() > maxLen)
        s = s.left(maxLen - 1) + QChar(0x2026);
    return s;
}
} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    createDownloadMenu();
    createCookiesMenu();
    setupLogArea();
    createHelpMenu();

    // Nothing can be downloaded until we know yt-dlp/ffmpeg are available.
    ui->btnDownLoad->setEnabled(false);
    ui->btnCancel->setEnabled(false);

    connect(ui->btnDownLoad, &QPushButton::clicked, this, &MainWindow::onBtnDownLoadClicked);
    connect(ui->btnCancel, &QPushButton::clicked, this, &MainWindow::onBtnCancelClicked);
    connect(ui->btnBrowseNet, &QPushButton::clicked, this, &MainWindow::onBtnBrowseNetClicked);
    connect(ui->btnOpenFolder, &QPushButton::clicked, this, &MainWindow::onBtnOpenFolderClicked);

    connect(QGuiApplication::clipboard(), &QClipboard::dataChanged,
            this, &MainWindow::onClipboardChanged);

    startDependencyCheck();
}

MainWindow::~MainWindow()
{
    if (m_downloadThread.isRunning()) {
        emit cancelDownloadRequested();
        m_downloadThread.quit();
        m_downloadThread.wait();
    }

    delete ui;
}

void MainWindow::createDownloadMenu()
{
    QMenu *downloadMenu = ui->menubar->addMenu(tr("&Download"));
    m_downloadMenu = downloadMenu;

    // One exclusive group across ALL submenus, so exactly one format is
    // ever checked in the whole Download menu.
    auto *formatGroup = new QActionGroup(this);
    formatGroup->setExclusive(true);

    using F = DownloadWorker::DownloadFormat;

    // "category" is shown in the format label, e.g. "Video + Audio > 1080p".
    auto addFormat = [&](QMenu *menu, const QString &category, const QString &text,
                         F fmt, bool checked = false) {
        QAction *a = menu->addAction(text);
        a->setCheckable(true);
        a->setChecked(checked);
        a->setData(static_cast<int>(fmt));
        a->setProperty("fullName", QStringLiteral("%1 > %2").arg(category, text));
        formatGroup->addAction(a);
    };

    const QString audioCat     = tr("Audio Only");
    const QString videoCat     = tr("Video + Audio");
    const QString videoOnlyCat = tr("Video Only (no audio)");

    QMenu *audioMenu = downloadMenu->addMenu(tr("&Audio Only (extract)"));
    addFormat(audioMenu, audioCat, tr("MP3"), F::MP3, true);   // default
    addFormat(audioMenu, audioCat, tr("M4A"), F::M4A);
    addFormat(audioMenu, audioCat, tr("WAV"), F::WAV);

    QMenu *videoMenu = downloadMenu->addMenu(tr("&Video + Audio (complete)"));
    addFormat(videoMenu, videoCat, tr("Best Quality"), F::VideoBest);
    addFormat(videoMenu, videoCat, tr("1080p"),        F::Video1080);
    addFormat(videoMenu, videoCat, tr("720p"),         F::Video720);
    addFormat(videoMenu, videoCat, tr("480p"),         F::Video480);

    QMenu *videoOnlyMenu = downloadMenu->addMenu(tr("Video &Only (no audio)"));
    addFormat(videoOnlyMenu, videoOnlyCat, tr("Best Quality"), F::VideoOnlyBest);
    addFormat(videoOnlyMenu, videoOnlyCat, tr("1080p"),        F::VideoOnly1080);
    addFormat(videoOnlyMenu, videoOnlyCat, tr("720p"),         F::VideoOnly720);
    addFormat(videoOnlyMenu, videoOnlyCat, tr("480p"),         F::VideoOnly480);

    connect(formatGroup, &QActionGroup::triggered,
            this, &MainWindow::selectDownloadFormat);

    ui->lblDownloadFormat->setText(
        tr("Format: %1").arg(QStringLiteral("Audio Only > MP3")));
}

void MainWindow::createCookiesMenu()
{
    QMenu *menu = ui->menubar->addMenu(tr("&Cookies"));
    auto *group = new QActionGroup(this);
    group->setExclusive(true);

    auto add = [&](const QString &label, const QString &id, bool checked = false) {
        QAction *a = menu->addAction(label);
        a->setCheckable(true);
        a->setChecked(checked);
        a->setData(id);
        group->addAction(a);
        if (checked)
            m_lastCookieAction = a;
        return a;
    };

    add(tr("None"), QString());
    add(tr("Firefox"),  QStringLiteral("firefox"), true);   // default
    add(tr("Chrome"),   QStringLiteral("chrome"));
    add(tr("Chromium"), QStringLiteral("chromium"));
    add(tr("Brave"),    QStringLiteral("brave"));
    add(tr("Edge"),     QStringLiteral("edge"));
    add(tr("Vivaldi"),  QStringLiteral("vivaldi"));
    add(tr("Opera"),    QStringLiteral("opera"));
    menu->addSeparator();
    add(tr("Custom browser/profile..."), QStringLiteral("@custom"));
    add(tr("cookies.txt file..."), QStringLiteral("@file"));

    m_cookiesBrowser = QStringLiteral("firefox");   // matches the checked default above

    connect(group, &QActionGroup::triggered, this, [this](QAction *a) {
        const QString id = a->data().toString();

        if (id == QStringLiteral("@file")) {
            const QString f = QFileDialog::getOpenFileName(
                this, tr("Select cookies.txt"), QDir::homePath(),
                tr("Cookie files (*.txt);;All files (*)"));
            if (f.isEmpty()) {                 // canceled: restore previous choice
                if (m_lastCookieAction)
                    m_lastCookieAction->setChecked(true);
                return;
            }
            m_cookiesFile = f;
            m_cookiesBrowser.clear();
            ui->logTextEdit->appendPlainText(tr("Cookies file: %1").arg(f));
        } else if (id == QStringLiteral("@custom")) {
            bool ok = false;
            const QString spec = QInputDialog::getText(
                this, tr("Cookies from browser"),
                tr("BROWSER[+KEYRING][:PROFILE]\n\n"
                   "Examples:\n"
                   "  firefox:/home/me/.mozilla/firefox/abcd1234.default-release\n"
                   "  chrome+kwallet6\n"
                   "  brave:/home/me/.config/BraveSoftware/Brave-Browser/Profile 1"),
                QLineEdit::Normal, m_customCookieSpec, &ok).trimmed();
            if (!ok || spec.isEmpty()) {       // canceled: restore previous choice
                if (m_lastCookieAction)
                    m_lastCookieAction->setChecked(true);
                return;
            }
            m_customCookieSpec = spec;
            m_cookiesBrowser = spec;
            m_cookiesFile.clear();
            ui->logTextEdit->appendPlainText(tr("Cookies from browser: %1").arg(spec));
        } else {
            m_cookiesBrowser = id;
            m_cookiesFile.clear();
            ui->logTextEdit->appendPlainText(
                id.isEmpty() ? tr("Cookies: none")
                             : tr("Cookies from browser: %1").arg(id));
        }
        m_lastCookieAction = a;
    });
}

void MainWindow::setupLogArea()
{
    // Cap the log so a long session can't grow it without limit.
    ui->logTextEdit->setMaximumBlockCount(5000);

    // Long status text must never force the window wider or spill outside
    // the label; it is clipped instead (the full text stays in the log).
    ui->lblDependencyStatus->setWordWrap(false);
    ui->lblDependencyStatus->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

    auto *clearAction = new QAction(tr("&Clear Log"), this);
    clearAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_L));
    connect(clearAction, &QAction::triggered, ui->logTextEdit, &QPlainTextEdit::clear);

    QMenu *logMenu = ui->menubar->addMenu(tr("&Log"));
    logMenu->addAction(clearAction);

    // Right-click in the log: the usual Copy / Select All, plus Clear Log.
    ui->logTextEdit->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(ui->logTextEdit, &QWidget::customContextMenuRequested, this,
            [this, clearAction](const QPoint &pos) {
                QMenu *menu = ui->logTextEdit->createStandardContextMenu();
                menu->addSeparator();
                menu->addAction(clearAction);
                menu->exec(ui->logTextEdit->mapToGlobal(pos));
                delete menu;
            });
}

void MainWindow::createHelpMenu()
{
    QMenu *helpMenu = ui->menubar->addMenu(tr("&Help"));

    QAction *aboutMeAction = helpMenu->addAction(tr("About &Me..."));
    connect(aboutMeAction, &QAction::triggered, this, [this]() {
        AboutMeDialog dlg(this);
        dlg.exec();
    });

    QAction *aboutAction = helpMenu->addAction(tr("&About UTube Downloader..."));
    connect(aboutAction, &QAction::triggered, this, [this]() {
        AboutDialog dlg(this);
        dlg.exec();
    });

    QAction *linksAction = helpMenu->addAction(tr("&Personal Links..."));
    connect(linksAction, &QAction::triggered, this, [this]() {
        LinksDialog dlg(this);
        dlg.exec();
    });

    QAction *sitesAction = helpMenu->addAction(tr("&Supported Sites..."));
    connect(sitesAction, &QAction::triggered, this, [this]() {
        SupportedSitesDialog dlg(this);
        dlg.exec();
    });

    helpMenu->addSeparator();

    QAction *aboutQtAction = helpMenu->addAction(tr("About &Qt"));
    connect(aboutQtAction, &QAction::triggered, qApp, &QApplication::aboutQt);
}

void MainWindow::selectDownloadFormat(QAction *action)
{
    if (!action)
        return;

    bool ok = false;
    const int value = action->data().toInt(&ok);
    if (!ok)
        return;

    m_downloadFormat = static_cast<DownloadWorker::DownloadFormat>(value);

    const QString fullName = action->property("fullName").toString();

    ui->lblDownloadFormat->setText(tr("Format: %1").arg(fullName));
    ui->logTextEdit->appendPlainText(
        QStringLiteral("Download format selected: %1").arg(fullName));
    statusBar()->showMessage(QStringLiteral("Format: %1").arg(fullName), 3000);
}

void MainWindow::startDependencyCheck()
{
    ui->downloadStatus->setValue(0);
    ui->logTextEdit->clear();
    ui->lblDependencyStatus->setText(QStringLiteral("Checking dependencies..."));

    m_depChecker = new DependencyChecker(this);

    connect(m_depChecker, &DependencyChecker::logMessage, this, &MainWindow::onDependencyLog);
    connect(m_depChecker, &DependencyChecker::progress, this, &MainWindow::onDependencyProgress);
    connect(m_depChecker, &DependencyChecker::finished, this, &MainWindow::onDependencyFinished);

    m_depChecker->check();
}

void MainWindow::onDependencyLog(const QString &message)
{
    ui->logTextEdit->appendPlainText(message);
    ui->lblDependencyStatus->setText(oneLine(message));
    statusBar()->showMessage(oneLine(message), 5000);
}

void MainWindow::onDependencyProgress(int percent)
{
    ui->downloadStatus->setValue(percent);
}

void MainWindow::onDependencyFinished(bool success)
{
    ui->btnDownLoad->setEnabled(success);

    if (success) {
        ui->lblDependencyStatus->setText(QStringLiteral("Ready to download."));
        statusBar()->showMessage(QStringLiteral("Ready."), 3000);
    } else {
        ui->lblDependencyStatus->setText(
            QStringLiteral("Missing dependencies - see log below."));
        statusBar()->showMessage(QStringLiteral("Missing dependencies."));
    }

    // The checker has done its job; it can be cleaned up whenever Qt gets
    // around to it (it's parented to this, so it'll also go with us).
    m_depChecker->deleteLater();
    m_depChecker = nullptr;
}

void MainWindow::onBtnDownLoadClicked()
{
    if (m_downloadThread.isRunning())
        return;

    const QString url = ui->URLLineEdit->text().trimmed();
    const QString outputDir = ui->line_EditPath->text().trimmed();
    // radioSingle is checked by default in the .ui, so a single track is
    // the default whenever neither/both somehow end up unchecked.
    const bool isPlaylist = ui->radioMulti->isChecked() && !ui->radioSingle->isChecked();

    if (url.isEmpty()) {
        ui->logTextEdit->appendPlainText(QStringLiteral("Please enter a URL first."));
        statusBar()->showMessage(QStringLiteral("Please enter a URL first."), 5000);
        return;
    }

    if (outputDir.isEmpty()) {
        ui->logTextEdit->appendPlainText(QStringLiteral("Please choose a destination folder first."));
        statusBar()->showMessage(QStringLiteral("Please choose a destination folder first."), 5000);
        return;
    }

    ui->logTextEdit->appendPlainText(QStringLiteral("---"));
    ui->downloadStatus->setValue(0);

    // No parent: QObject::moveToThread() requires the object be parentless.
    m_downloadWorker = new DownloadWorker(url, outputDir, isPlaylist, m_downloadFormat);
    m_downloadWorker->setCookiesFromBrowser(m_cookiesBrowser);
    m_downloadWorker->setCookiesFile(m_cookiesFile);
    m_downloadWorker->moveToThread(&m_downloadThread);

    connect(&m_downloadThread, &QThread::started, m_downloadWorker, &DownloadWorker::start);
    connect(m_downloadWorker, &DownloadWorker::logMessage, this, &MainWindow::onDownloadLog);
    connect(m_downloadWorker, &DownloadWorker::progress, this, &MainWindow::onDownloadProgress);
    connect(m_downloadWorker, &DownloadWorker::finished, this, &MainWindow::onDownloadFinished);
    connect(this, &MainWindow::cancelDownloadRequested, m_downloadWorker, &DownloadWorker::cancel);
    // Once the thread's event loop actually stops, it's safe to delete the worker.
    connect(&m_downloadThread, &QThread::finished, m_downloadWorker, &QObject::deleteLater);

    setDownloadUiRunning(true);
    m_downloadThread.start();
}

void MainWindow::onBtnCancelClicked()
{
    if (!m_downloadThread.isRunning())
        return;

    emit cancelDownloadRequested();
}

void MainWindow::onDownloadLog(const QString &message)
{
    ui->logTextEdit->appendPlainText(message);
    statusBar()->showMessage(oneLine(message), 5000);
}

void MainWindow::onDownloadProgress(int percent)
{
    ui->downloadStatus->setValue(percent);
}

void MainWindow::onDownloadFinished(bool success, const QString &message)
{
    m_downloadThread.quit();
    m_downloadThread.wait();
    m_downloadWorker = nullptr; // deleted via the QThread::finished -> deleteLater connection

    setDownloadUiRunning(false);
    ui->downloadStatus->setValue(success ? 100 : 0);
    ui->lblDependencyStatus->setText(oneLine(message));
    ui->lblDependencyStatus->setToolTip(message);
    statusBar()->showMessage(oneLine(message), success ? 3000 : 15000);
}

void MainWindow::setDownloadUiRunning(bool running)
{
    ui->btnDownLoad->setEnabled(!running);
    ui->btnCancel->setEnabled(running);
    ui->URLLineEdit->setEnabled(!running);
    ui->line_EditPath->setEnabled(!running);
    ui->radioSingle->setEnabled(!running);
    ui->radioMulti->setEnabled(!running);
    ui->btnOpenFolder->setEnabled(!running);
    // Don't let the format change underneath a running download.
    if (m_downloadMenu)
        m_downloadMenu->menuAction()->setEnabled(!running);
}

void MainWindow::onBtnBrowseNetClicked()
{
    // QDesktopServices::openUrl() just asks the OS to launch the default
    // browser and returns right away, so it is safe to call directly from
    // the GUI thread (Qt's docs recommend this).
    QDesktopServices::openUrl(QUrl(QStringLiteral("https://www.youtube.com/")));

    ui->logTextEdit->appendPlainText(
        QStringLiteral("Opened YouTube. Copy a video's URL and it'll be filled in automatically."));
    statusBar()->showMessage(QStringLiteral("Copy a YouTube link to auto-fill the URL field."), 5000);
}

void MainWindow::onBtnOpenFolderClicked()
{
    const QString currentPath = ui->line_EditPath->text().trimmed();
    const QString startDir = currentPath.isEmpty()
        ? QStandardPaths::writableLocation(QStandardPaths::MusicLocation)
        : currentPath;

    const QString dir = QFileDialog::getExistingDirectory(
        this, tr("Select Destination Folder"), startDir);

    if (dir.isEmpty())
        return; // user canceled

    ui->line_EditPath->setText(dir);
    ui->logTextEdit->appendPlainText(QStringLiteral("Destination folder set to: %1").arg(dir));
}

void MainWindow::onClipboardChanged()
{
    // Don't yank the URL field out from under a running download.
    if (m_downloadThread.isRunning())
        return;

    const QString text = QGuiApplication::clipboard()->text().trimmed();
    if (text.isEmpty())
        return;

    static const QRegularExpression youtubeUrlRe(
        QStringLiteral(R"(^(?:https?://)?(?:www\.|music\.|m\.)?)"
                        R"((?:youtube\.com/(?:watch\?[^\s]*v=|shorts/)|youtu\.be/)[\w-]+)"),
        QRegularExpression::CaseInsensitiveOption);

    if (!youtubeUrlRe.match(text).hasMatch())
        return;

    if (ui->URLLineEdit->text().trimmed() == text)
        return; // already filled in, nothing to do

    ui->URLLineEdit->setText(text);
    ui->logTextEdit->appendPlainText(QStringLiteral("Detected YouTube URL on clipboard, filled in automatically."));
    statusBar()->showMessage(QStringLiteral("URL auto-filled from clipboard."), 4000);
}
