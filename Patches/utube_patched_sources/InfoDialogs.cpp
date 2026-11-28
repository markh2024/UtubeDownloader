#include "InfoDialogs.h"

#include "DependencyChecker.h"

#include <QCoreApplication>
#include <QDate>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QScreen>
#include <QStandardPaths>
#include <QTextBrowser>
#include <QUrl>
#include <QVBoxLayout>

namespace {

// Edit these in one place.
constexpr char kAppName[]    = "UTube Downloader";
constexpr char kAppVersion[] = "1.0.0";
constexpr char kAuthor[]     = "Mark";

struct LinkInfo {
    const char *name;
    const char *url;
};

const LinkInfo kLinks[] = {
    { "GitHub",    "https://github.com/" },
    { "Facebook",  "https://www.facebook.com/mark.harrington.14289/" },
    { "Instagram", "https://www.instagram.com/markukh2021/?hl=en" },
    { "Homepage",  "https://eliteprojects.x10host.com/" },
    { "Threads",   "https://www.threads.com/@markukh2021" },
};

constexpr char kAboutMeFileName[] = "aboutme.html";

// Circular photo with a transparent surround (the PNG already has an alpha
// channel; this just scales it smoothly for the current screen).
QPixmap circularPhoto(int logicalSize)
{
    const qreal dpr = qGuiApp && qGuiApp->primaryScreen()
                          ? qGuiApp->primaryScreen()->devicePixelRatio()
                          : 1.0;
    QPixmap src(QStringLiteral(":/images/me_circle.png"));
    if (src.isNull())
        return src;

    QPixmap scaled = src.scaled(QSize(logicalSize, logicalSize) * dpr,
                                Qt::KeepAspectRatio, Qt::SmoothTransformation);
    scaled.setDevicePixelRatio(dpr);
    return scaled;
}

QLabel *makePhotoLabel(int logicalSize)
{
    auto *label = new QLabel;
    label->setPixmap(circularPhoto(logicalSize));
    label->setFixedSize(logicalSize, logicalSize);
    label->setAttribute(Qt::WA_TranslucentBackground);
    label->setStyleSheet(QStringLiteral("background: transparent;"));
    return label;
}

// Where the editable About Me file lives:
//   1. next to the executable (if you put an aboutme.html there), else
//   2. the per-user config folder (e.g. ~/.config/UTube_DownLoader/aboutme.html),
//      which is created from the built-in default the first time it's needed.
QString aboutMeFilePath()
{
    const QString name = QString::fromLatin1(kAboutMeFileName);

    const QString besideExe = QCoreApplication::applicationDirPath() + QLatin1Char('/') + name;
    if (QFileInfo::exists(besideExe))
        return besideExe;

    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    const QString inConfig = dir + QLatin1Char('/') + name;
    if (QFileInfo::exists(inConfig))
        return inConfig;

    if (!dir.isEmpty() && QDir().mkpath(dir)
        && QFile::copy(QStringLiteral(":/text/aboutme.html"), inConfig)) {
        // Files copied out of a Qt resource are read-only; make it editable.
        QFile::setPermissions(inConfig,
                              QFileDevice::ReadOwner | QFileDevice::WriteOwner |
                              QFileDevice::ReadUser  | QFileDevice::WriteUser |
                              QFileDevice::ReadGroup | QFileDevice::ReadOther);
        return inConfig;
    }
    return QString();
}

QString readTextFile(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return QString();
    return QString::fromUtf8(f.readAll());
}

} // namespace

// ---------------------------------------------------------------------------
// AboutMeDialog
// ---------------------------------------------------------------------------

AboutMeDialog::AboutMeDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("About Me"));
    setModal(true);
    resize(680, 620);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 18, 20, 14);
    layout->setSpacing(12);

    // Header: photo on the left, name/tagline on the right.
    auto *header = new QHBoxLayout;
    header->setSpacing(18);
    header->addWidget(makePhotoLabel(120), 0, Qt::AlignTop);

    auto *headerText = new QLabel(
        QStringLiteral("<div style='font-family: Georgia, \"DejaVu Serif\", serif;"
                       " font-size:22pt; color:#8ab4ff;'>%1</div>"
                       "<div style='color:#e0b45a; font-style:italic; font-size:12pt;'>"
                       "&ldquo;Veni, vidi, vici&rdquo;</div>")
            .arg(QString::fromLatin1(kAuthor)));
    headerText->setTextFormat(Qt::RichText);
    header->addWidget(headerText, 1, Qt::AlignVCenter);
    layout->addLayout(header);

    // Body: the editable HTML file.
    m_filePath = aboutMeFilePath();

    QString html = m_filePath.isEmpty() ? QString() : readTextFile(m_filePath);
    if (html.isEmpty()) {
        // Last resort: fall back to the copy built into the program.
        html = readTextFile(QStringLiteral(":/text/aboutme.html"));
    }

    auto *browser = new QTextBrowser;
    browser->setOpenExternalLinks(true);
    browser->setFrameShape(QFrame::NoFrame);
    browser->document()->setDocumentMargin(10);
    browser->setHtml(html);
    layout->addWidget(browser, 1);

    // Footer: where the file is, plus an edit shortcut.
    auto *footer = new QHBoxLayout;
    auto *pathLabel = new QLabel(m_filePath.isEmpty()
                                     ? tr("Using built-in text (no editable file available).")
                                     : tr("Edit: %1").arg(QDir::toNativeSeparators(m_filePath)));
    pathLabel->setStyleSheet(QStringLiteral("color: #a0a0aa; font-size: 9pt;"));
    pathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    pathLabel->setWordWrap(true);
    footer->addWidget(pathLabel, 1);

    if (!m_filePath.isEmpty()) {
        auto *editButton = new QPushButton(tr("Edit File..."));
        editButton->setToolTip(tr("Open aboutme.html in your default editor. "
                                  "Re-open this window to see your changes."));
        connect(editButton, &QPushButton::clicked, this, [this]() {
            QDesktopServices::openUrl(QUrl::fromLocalFile(m_filePath));
        });
        footer->addWidget(editButton);
    }

    auto *closeButton = new QPushButton(tr("Close"));
    closeButton->setDefault(true);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);
    footer->addWidget(closeButton);

    layout->addLayout(footer);
}

// ---------------------------------------------------------------------------
// AboutDialog
// ---------------------------------------------------------------------------

AboutDialog::AboutDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("About %1").arg(QLatin1String(kAppName)));
    setModal(true);
    setMinimumWidth(460);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 16);
    layout->setSpacing(10);

    auto *title = new QLabel(QStringLiteral("<span style='font-size:20pt; font-weight:bold;'>%1</span>")
                                 .arg(QLatin1String(kAppName)));
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    auto *version = new QLabel(tr("Version %1").arg(QLatin1String(kAppVersion)));
    version->setAlignment(Qt::AlignCenter);
    version->setStyleSheet(QStringLiteral("color: #8ab4ff;"));
    layout->addWidget(version);

    auto *desc = new QLabel(
        tr("A simple desktop front end for downloading YouTube content as "
           "complete video with audio, audio only (MP3, M4A, WAV), or video "
           "only, in a choice of qualities."));
    desc->setWordWrap(true);
    desc->setAlignment(Qt::AlignCenter);
    layout->addWidget(desc);

    auto *credits = new QLabel(
        tr("Powered by <a href=\"https://github.com/yt-dlp/yt-dlp\">yt-dlp</a> "
           "and <a href=\"https://ffmpeg.org/\">FFmpeg</a>.<br>"
           "Built with Qt %1.").arg(QString::fromLatin1(qVersion())));
    credits->setTextFormat(Qt::RichText);
    credits->setAlignment(Qt::AlignCenter);
    credits->setOpenExternalLinks(true);
    layout->addWidget(credits);

    auto *notice = new QLabel(
        tr("Please only download content you own or have permission to "
           "download, and respect the terms of service of the sites you use."));
    notice->setWordWrap(true);
    notice->setAlignment(Qt::AlignCenter);
    notice->setStyleSheet(QStringLiteral("color: #a0a0aa; font-size: 9pt;"));
    layout->addWidget(notice);

    auto *copyright = new QLabel(
        tr("\u00A9 %1 %2").arg(QDate::currentDate().year()).arg(QLatin1String(kAuthor)));
    copyright->setAlignment(Qt::AlignCenter);
    copyright->setStyleSheet(QStringLiteral("color: #a0a0aa;"));
    layout->addWidget(copyright);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

// ---------------------------------------------------------------------------
// LinksDialog
// ---------------------------------------------------------------------------

LinksDialog::LinksDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Personal Links"));
    setModal(true);
    setMinimumWidth(520);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 16);
    layout->setSpacing(14);

    // Header with the circular photo.
    auto *header = new QHBoxLayout;
    header->setSpacing(18);
    header->addWidget(makePhotoLabel(110), 0, Qt::AlignVCenter);

    auto *headerText = new QLabel(
        QStringLiteral("<div style='font-family: Georgia, \"DejaVu Serif\", serif;"
                       " font-size:18pt; color:#8ab4ff;'>Find me online</div>"
                       "<div style='color:#a0a0aa;'>%1</div>")
            .arg(QString::fromLatin1(kAuthor)));
    headerText->setTextFormat(Qt::RichText);
    header->addWidget(headerText, 1, Qt::AlignVCenter);
    layout->addLayout(header);

    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(8);
    grid->setColumnStretch(1, 1);

    int row = 0;
    for (const LinkInfo &info : kLinks) {
        const QString name = QString::fromLatin1(info.name);
        const QString url  = QString::fromLatin1(info.url);

        auto *button = new QPushButton(name);
        button->setMinimumSize(110, 32);
        button->setToolTip(url);
        button->setCursor(Qt::PointingHandCursor);
        connect(button, &QPushButton::clicked, this, [url]() {
            QDesktopServices::openUrl(QUrl(url));
        });

        auto *urlLabel = new QLabel(url);
        urlLabel->setStyleSheet(QStringLiteral("color: #a0a0aa; font-size: 9pt;"));
        urlLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);

        grid->addWidget(button, row, 0);
        grid->addWidget(urlLabel, row, 1);
        ++row;
    }
    layout->addLayout(grid);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

// ---------------------------------------------------------------------------
// SupportedSitesDialog
// ---------------------------------------------------------------------------

SupportedSitesDialog::SupportedSitesDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Supported Sites"));
    setModal(true);
    resize(520, 580);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 18, 20, 14);
    layout->setSpacing(10);

    auto *intro = new QLabel(
        tr("These are the sites yt-dlp has an extractor for. Paste a link from any of "
           "them into the URL box. Entries marked CURRENTLY BROKEN are known to be "
           "failing right now."));
    intro->setWordWrap(true);
    layout->addWidget(intro);

    m_filter = new QLineEdit;
    m_filter->setObjectName(QStringLiteral("filterEdit"));
    m_filter->setPlaceholderText(tr("Filter, e.g. vimeo"));
    m_filter->setClearButtonEnabled(true);
    layout->addWidget(m_filter);

    m_view = new QPlainTextEdit;
    m_view->setObjectName(QStringLiteral("listView"));
    m_view->setReadOnly(true);
    m_view->setLineWrapMode(QPlainTextEdit::NoWrap);
    layout->addWidget(m_view, 1);

    m_status = new QLabel;
    m_status->setObjectName(QStringLiteral("statusLabel"));
    m_status->setStyleSheet(QStringLiteral("color: #a0a0aa; font-size: 9pt;"));
    layout->addWidget(m_status);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    connect(m_filter, &QLineEdit::textChanged, this, &SupportedSitesDialog::applyFilter);

    const QString ytDlp = DependencyChecker::locateYtDlp();
    if (ytDlp.isEmpty()) {
        m_status->setText(tr("yt-dlp could not be found."));
        return;
    }

    m_status->setText(tr("Loading..."));

    m_proc = new QProcess(this);
    m_proc->setProcessChannelMode(QProcess::SeparateChannels);

    connect(m_proc, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            m_status->setText(tr("Could not run yt-dlp."));
    });

    connect(m_proc, &QProcess::finished, this,
            [this](int exitCode, QProcess::ExitStatus status) {
                if (status != QProcess::NormalExit || exitCode != 0) {
                    m_status->setText(tr("yt-dlp failed to list extractors (exit code %1).")
                                          .arg(exitCode));
                    return;
                }
                const QString out = QString::fromUtf8(m_proc->readAllStandardOutput());
                m_lines.clear();
                for (const QString &line : out.split(QLatin1Char('\n'), Qt::SkipEmptyParts))
                    m_lines << line.trimmed();
                applyFilter();
            });

    m_proc->start(ytDlp, {QStringLiteral("--list-extractors")});
}

SupportedSitesDialog::~SupportedSitesDialog()
{
    // The dialog may be closed while yt-dlp is still starting up.
    if (m_proc && m_proc->state() != QProcess::NotRunning) {
        m_proc->kill();
        m_proc->waitForFinished(1000);
    }
}

void SupportedSitesDialog::applyFilter()
{
    const QString needle = m_filter->text().trimmed();

    QStringList shown;
    for (const QString &line : std::as_const(m_lines)) {
        if (needle.isEmpty() || line.contains(needle, Qt::CaseInsensitive))
            shown << line;
    }

    m_view->setPlainText(shown.join(QLatin1Char('\n')));
    m_status->setText(tr("%1 of %2 extractors").arg(shown.size()).arg(m_lines.size()));
}
