#include "DownloadWorker.h"

#include "DependencyChecker.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QTimer>
#include <utility>

namespace {
// "[download]  45.2% of   3.45MiB at  1.23MiB/s ETA 00:02"
const QRegularExpression kPercentRe(QStringLiteral(R"(\[download\]\s+(\d{1,3}(?:\.\d+)?)%)"));
// "[download] Downloading item 2 of 5"
const QRegularExpression kItemRe(
    QStringLiteral(R"(Downloading item\s+(\d+)\s+of\s+(\d+))"));
// yt-dlp: "This video is DRM protected" (as a warning, then as the error).
// Deliberately NOT the milder "...formats have been skipped as they are DRM
// protected", which also shows up on videos that download fine via other clients.
const QRegularExpression kDrmRe(QStringLiteral("This video is DRM protected"),
                                QRegularExpression::CaseInsensitiveOption);

// Finds the Firefox profile folder that really holds cookies.sqlite.
// (Not the ~/.cache/mozilla/... folder, which never contains cookies.)
// If several profiles exist, the one whose cookie database was written to
// most recently wins, i.e. the profile you actually browse with.
QString firefoxProfileWithCookies()
{
    const QString home = QDir::homePath();
    const QStringList roots{
        home + QStringLiteral("/.mozilla/firefox"),
        home + QStringLiteral("/.config/mozilla/firefox"),
        home + QStringLiteral("/.var/app/org.mozilla.firefox/.mozilla/firefox"),
        home + QStringLiteral("/snap/firefox/common/.mozilla/firefox")
    };

    QString best;
    QDateTime bestTime;

    for (const QString &root : roots) {
        const QFileInfoList dirs =
            QDir(root).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QFileInfo &dir : dirs) {
            const QFileInfo db(dir.absoluteFilePath() + QStringLiteral("/cookies.sqlite"));
            if (!db.isFile())
                continue;

            // Firefox writes to the -wal file first, so check it too.
            QDateTime t = db.lastModified();
            const QFileInfo wal(db.absoluteFilePath() + QStringLiteral("-wal"));
            if (wal.isFile() && wal.lastModified() > t)
                t = wal.lastModified();

            if (best.isEmpty() || t > bestTime) {
                best = dir.absoluteFilePath();
                bestTime = t;
            }
        }
    }
    return best;
}
}

DownloadWorker::DownloadWorker(QString url,
                               QString outputDir,
                               bool isPlaylist,
                               DownloadFormat format,
                               QObject *parent)
    : QObject(parent)
    , m_url(std::move(url))
    , m_outputDir(std::move(outputDir))
    , m_isPlaylist(isPlaylist)
    , m_format(format)
{
}

DownloadWorker::~DownloadWorker()
{
    if (m_process && m_process->state() != QProcess::NotRunning) {
        m_process->kill();
        m_process->waitForFinished(1000);
    }
}

void DownloadWorker::start()
{
    if (m_url.trimmed().isEmpty()) {
        emit logMessage(QStringLiteral("No URL was provided."));
        emit finished(false, QStringLiteral("No URL was provided."));
        return;
    }

    if (m_outputDir.trimmed().isEmpty()) {
        emit logMessage(QStringLiteral("No destination folder was selected."));
        emit finished(false, QStringLiteral("No destination folder was selected."));
        return;
    }

    QDir dir(m_outputDir);
    if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
        const QString msg = QStringLiteral("Could not create folder: %1").arg(m_outputDir);
        emit logMessage(msg);
        emit finished(false, msg);
        return;
    }

    const QString ytDlpPath = DependencyChecker::locateYtDlp();
    if (ytDlpPath.isEmpty()) {
        const QString msg = QStringLiteral("yt-dlp could not be found.");
        emit logMessage(msg);
        emit finished(false, msg);
        return;
    }

    QString outputTemplate = m_outputDir + QStringLiteral("/%(title)s.%(ext)s");

    // Video-only files get a suffix so they don't collide with a complete
    // video of the same title in the same folder.
    const bool videoOnly =
        m_format == DownloadFormat::VideoOnlyBest ||
        m_format == DownloadFormat::VideoOnly1080 ||
        m_format == DownloadFormat::VideoOnly720  ||
        m_format == DownloadFormat::VideoOnly480;
    if (videoOnly)
        outputTemplate = m_outputDir + QStringLiteral("/%(title)s_video-only.%(ext)s");

    QStringList args;
    args << QStringLiteral("--newline")
         << QStringLiteral("--restrict-filenames")
         << (m_isPlaylist ? QStringLiteral("--yes-playlist")
                          : QStringLiteral("--no-playlist"))
         << QStringLiteral("-o") << outputTemplate;

    // Recent yt-dlp needs an external JavaScript runtime for YouTube.
    const DependencyChecker::JsRuntime js = DependencyChecker::locateJsRuntime();
    if (!js.name.isEmpty()) {
        args << QStringLiteral("--js-runtimes")
             << QStringLiteral("%1:%2").arg(js.name, js.path);
        emit logMessage(QStringLiteral("Using JS runtime: %1").arg(js.name));
    } else {
        emit logMessage(QStringLiteral(
            "No JS runtime found (install deno or nodejs); some formats may be missing."));
    }

    if (!m_cookiesFile.isEmpty()) {
        args << QStringLiteral("--cookies") << m_cookiesFile;
        emit logMessage(QStringLiteral("Using cookies file."));
    } else if (!m_cookiesBrowser.isEmpty()) {
        QString spec = m_cookiesBrowser;

        // Plain "firefox": point yt-dlp at the profile that holds cookies.sqlite.
        if (spec == QLatin1String("firefox")) {
            const QString profile = firefoxProfileWithCookies();
            if (!profile.isEmpty())
                spec = QStringLiteral("firefox:%1").arg(profile);
            else
                emit logMessage(QStringLiteral(
                    "Could not find a Firefox profile containing cookies.sqlite; "
                    "letting yt-dlp search on its own."));
        }

        args << QStringLiteral("--cookies-from-browser") << spec;
        emit logMessage(QStringLiteral("Using cookies from %1.").arg(spec));
    }

    auto completeVideo = [&](const QString &heightFilter, const QString &label) {
        // heightFilter is e.g. "[height<=1080]" or empty for best.
        args << QStringLiteral("-f")
             << QStringLiteral("bestvideo%1+bestaudio/best%1").arg(heightFilter)
             << QStringLiteral("--merge-output-format") << QStringLiteral("mp4");
        emit logMessage(QStringLiteral("Format: %1 (video + audio)").arg(label));
    };

    auto onlyVideo = [&](const QString &heightFilter, const QString &label) {
        args << QStringLiteral("-f")
             << QStringLiteral("bestvideo%1[ext=mp4]/bestvideo%1").arg(heightFilter);
        emit logMessage(QStringLiteral("Format: %1 (video only, no audio)").arg(label));
    };

    auto audioOnly = [&](const QString &codec, bool setQuality) {
        args << QStringLiteral("-x")
             << QStringLiteral("--audio-format") << codec;
        if (setQuality)
            args << QStringLiteral("--audio-quality") << QStringLiteral("0");
        emit logMessage(QStringLiteral("Format: %1 audio").arg(codec.toUpper()));
    };

    switch (m_format) {
    case DownloadFormat::MP3:  audioOnly(QStringLiteral("mp3"), true);  break;
    case DownloadFormat::M4A:  audioOnly(QStringLiteral("m4a"), true);  break;
    case DownloadFormat::WAV:  audioOnly(QStringLiteral("wav"), false); break;

    case DownloadFormat::VideoBest:  completeVideo(QString(), QStringLiteral("Best quality")); break;
    case DownloadFormat::Video1080:  completeVideo(QStringLiteral("[height<=1080]"), QStringLiteral("1080p")); break;
    case DownloadFormat::Video720:   completeVideo(QStringLiteral("[height<=720]"),  QStringLiteral("720p"));  break;
    case DownloadFormat::Video480:   completeVideo(QStringLiteral("[height<=480]"),  QStringLiteral("480p"));  break;

    case DownloadFormat::VideoOnlyBest: onlyVideo(QString(), QStringLiteral("Best quality")); break;
    case DownloadFormat::VideoOnly1080: onlyVideo(QStringLiteral("[height<=1080]"), QStringLiteral("1080p")); break;
    case DownloadFormat::VideoOnly720:  onlyVideo(QStringLiteral("[height<=720]"),  QStringLiteral("720p"));  break;
    case DownloadFormat::VideoOnly480:  onlyVideo(QStringLiteral("[height<=480]"),  QStringLiteral("480p"));  break;
    }

    args << m_url;

    emit logMessage(m_isPlaylist
                         ? QStringLiteral("Starting playlist download...")
                         : QStringLiteral("Starting download..."));
    emit progress(0);

    m_process = new QProcess(this);
    m_process->setProcessChannelMode(QProcess::SeparateChannels);

    connect(m_process, &QProcess::readyReadStandardOutput, this,
            &DownloadWorker::onReadyReadStandardOutput);
    connect(m_process, &QProcess::readyReadStandardError, this,
            &DownloadWorker::onReadyReadStandardError);
    connect(m_process, &QProcess::finished, this, &DownloadWorker::onProcessFinished);
    connect(m_process, &QProcess::errorOccurred, this,
            &DownloadWorker::onProcessErrorOccurred);

    m_process->start(ytDlpPath, args);
}

void DownloadWorker::cancel()
{
    m_canceled = true;

    if (!m_process || m_process->state() == QProcess::NotRunning)
        return;

    emit logMessage(QStringLiteral("Cancelling..."));
    m_process->terminate();

    // Give yt-dlp/ffmpeg a moment to shut down cleanly, then force it.
    QTimer::singleShot(2000, m_process, [process = m_process]() {
        if (process->state() != QProcess::NotRunning)
            process->kill();
    });
}

void DownloadWorker::onReadyReadStandardOutput()
{
    if (!m_process)
        return;

    while (m_process->canReadLine()) {
        const QString line = QString::fromLocal8Bit(m_process->readLine()).trimmed();
        if (!line.isEmpty())
            handleOutputLine(line);
    }
}

void DownloadWorker::onReadyReadStandardError()
{
    if (!m_process)
        return;

    const QString chunk = QString::fromLocal8Bit(m_process->readAllStandardError());
    if (chunk.trimmed().isEmpty())
        return;

    m_stderrTail += chunk;
    if (!m_drmDetected && m_stderrTail.contains(kDrmRe))
        m_drmDetected = true;
    if (m_stderrTail.size() > 2000)
        m_stderrTail = m_stderrTail.right(2000);

    for (const QString &line : chunk.split(QLatin1Char('\n'), Qt::SkipEmptyParts))
        emit logMessage(line.trimmed());
}

void DownloadWorker::handleOutputLine(const QString &line)
{
    const QRegularExpressionMatch itemMatch = kItemRe.match(line);
    if (itemMatch.hasMatch()) {
        m_currentItem = itemMatch.captured(1).toInt();
        m_totalItems = qMax(1, itemMatch.captured(2).toInt());
        emit logMessage(line);
        return;
    }

    const QRegularExpressionMatch percentMatch = kPercentRe.match(line);
    if (percentMatch.hasMatch()) {
        const double filePercent = percentMatch.captured(1).toDouble();
        const double overall = ((m_currentItem - 1) * 100.0 + filePercent) / m_totalItems;
        emit progress(qBound(0, static_cast<int>(overall), 99));
        return;
    }

    // Anything else (extraction, merging, destination filenames, etc.) is
    // useful context for the log, and isn't nearly as noisy as the
    // per-percent download lines above.
    emit logMessage(line);
}

void DownloadWorker::onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    if (m_canceled) {
        emit logMessage(QStringLiteral("Download canceled."));
        emit finished(false, QStringLiteral("Canceled by user."));
        return;
    }

    if (exitStatus == QProcess::NormalExit && exitCode == 0) {
        emit progress(100);
        emit logMessage(QStringLiteral("Download complete."));
        emit finished(true, QStringLiteral("Download complete."));
        return;
    }

    if (m_drmDetected) {
        const QString msg = QStringLiteral("This video is DRM-protected and can't be downloaded.");
        emit logMessage(msg);
        emit logMessage(QStringLiteral(
            "YouTube only offers preview images for it (typical for rentals, films and "
            "some licensed music videos), and yt-dlp does not download DRM streams."));
        emit finished(false, msg);
        return;
    }

    // Everything yt-dlp printed has already been logged line by line, so the
    // log only needs a short note, and the summary only needs the real reason:
    // the last "ERROR:" line.
    QString reason;
    const QStringList lines = m_stderrTail.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (qsizetype i = lines.size() - 1; i >= 0; --i) {
        if (lines.at(i).trimmed().startsWith(QLatin1String("ERROR:"))) {
            reason = lines.at(i).trimmed();
            break;
        }
    }

    const QString msg = QStringLiteral("yt-dlp exited with code %1.").arg(exitCode);
    emit logMessage(msg);
    emit finished(false, reason.isEmpty() ? msg : msg + QLatin1Char(' ') + reason);
}

void DownloadWorker::onProcessErrorOccurred(QProcess::ProcessError error)
{
    if (error != QProcess::FailedToStart)
        return; // other errors are followed by finished(), handled above

    const QString msg = QStringLiteral("Failed to start yt-dlp.");
    emit logMessage(msg);
    emit finished(false, msg);
}
