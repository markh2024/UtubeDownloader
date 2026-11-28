#include "DependencyChecker.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QProcess>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTimer>

namespace {
constexpr char kLatestReleaseUrl[] =
    "https://api.github.com/repos/yt-dlp/yt-dlp/releases/latest";
constexpr char kNodeDistUrl[] = "https://nodejs.org/dist";

// Release channel for yt-dlp self-updates: "stable" or "nightly".
// Nightly gets YouTube fixes first, but is less tested.
constexpr char kYtDlpUpdateChannel[] = "stable";
constexpr int kUpdateTimeoutMs = 60000;

QNetworkRequest makeRequest(const QUrl &url)
{
    QNetworkRequest request{url};
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QCoreApplication::applicationName().isEmpty()
                          ? QStringLiteral("UTube_DownLoader")
                          : QCoreApplication::applicationName());
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    return request;
}
}

DependencyChecker::DependencyChecker(QObject *parent)
    : QObject(parent)
{
}

void DependencyChecker::check()
{
    emit progress(0);

    if (ytDlpExists()) {
        emit logMessage(QStringLiteral("yt-dlp found."));
        emit progress(50);
        updateYtDlp();
        return;
    }

    emit logMessage(QStringLiteral("yt-dlp not found, downloading latest release..."));
    downloadYtDlp();
}

void DependencyChecker::finishCheck()
{
    if (locateJsRuntime().name.isEmpty()) {
        emit logMessage(QStringLiteral(
            "Warning: no JavaScript runtime (deno/node/bun) found. "
            "Some YouTube formats may be missing. Install deno or nodejs."));
    }

    if (ffmpegExists()) {
        emit logMessage(QStringLiteral("ffmpeg found."));
        emit progress(100);
        emit finished(true);
    } else {
        emit logMessage(QStringLiteral(
            "ffmpeg was not found. Please install ffmpeg and make sure it is on your PATH."));
        emit progress(100);
        emit finished(false);
    }
}

bool DependencyChecker::ytDlpExists() const
{
    return !locateYtDlp().isEmpty();
}

bool DependencyChecker::ffmpegExists() const
{
    return !locateFfmpeg().isEmpty();
}

QString DependencyChecker::ytDlpPath() const
{
    const QString dir = QDir::homePath() + QStringLiteral("/.local/bin");
#ifdef Q_OS_WIN
    return dir + QStringLiteral("/yt-dlp.exe");
#else
    return dir + QStringLiteral("/yt-dlp");
#endif
}

QString DependencyChecker::locateYtDlp()
{
    const QString dir = QDir::homePath() + QStringLiteral("/.local/bin");
#ifdef Q_OS_WIN
    const QString localPath = dir + QStringLiteral("/yt-dlp.exe");
#else
    const QString localPath = dir + QStringLiteral("/yt-dlp");
#endif

    const QFileInfo local(localPath);
    if (local.exists() && local.isFile() && local.isExecutable())
        return local.absoluteFilePath();

    return QStandardPaths::findExecutable(QStringLiteral("yt-dlp"));
}

QString DependencyChecker::locateFfmpeg()
{
    return QStandardPaths::findExecutable(QStringLiteral("ffmpeg"));
}

DependencyChecker::JsRuntime DependencyChecker::locateJsRuntime()
{
    const QStringList extraDirs{
        QDir::homePath() + QStringLiteral("/.deno/bin"),
        QDir::homePath() + QStringLiteral("/.bun/bin"),
        QDir::homePath() + QStringLiteral("/.local/bin")
    };

    for (const QString &name : {QStringLiteral("deno"), QStringLiteral("node"),
                                QStringLiteral("bun")}) {
        QString path = QStandardPaths::findExecutable(name);
        if (path.isEmpty())
            path = QStandardPaths::findExecutable(name, extraDirs);
        if (!path.isEmpty())
            return { name, path };
    }
    return {};
}

QString DependencyChecker::platformAssetName()
{
#if defined(Q_OS_WIN)
    return QStringLiteral("yt-dlp.exe");
#elif defined(Q_OS_MACOS)
    return QStringLiteral("yt-dlp_macos");
#elif defined(Q_OS_LINUX)
    return QStringLiteral("yt-dlp_linux");
#else
    return QStringLiteral("yt-dlp");
#endif
}

void DependencyChecker::downloadYtDlp()
{
    fetchLatestReleaseInfo();
}

void DependencyChecker::fetchLatestReleaseInfo()
{
    QNetworkRequest request{QUrl(QString::fromLatin1(kLatestReleaseUrl))};
    // GitHub's API rejects requests that don't send a User-Agent.
    request.setHeader(QNetworkRequest::UserAgentHeader,
                       QCoreApplication::applicationName().isEmpty()
                           ? QStringLiteral("UTube_DownLoader")
                           : QCoreApplication::applicationName());
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                          QNetworkRequest::NoLessSafeRedirectPolicy);

    emit logMessage(QStringLiteral("Looking up latest yt-dlp release..."));
    emit progress(5);

    m_reply = m_network.get(request);

    connect(m_reply, &QNetworkReply::finished, this, [this]() {
        QNetworkReply *reply = m_reply;
        m_reply = nullptr;
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit logMessage(QStringLiteral("Failed to look up latest yt-dlp release: %1")
                                 .arg(reply->errorString()));
            emit finished(false);
            return;
        }

        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        if (!doc.isObject()) {
            emit logMessage(QStringLiteral(
                "Unexpected response while looking up the latest yt-dlp release."));
            emit finished(false);
            return;
        }

        const QJsonArray assets = doc.object().value(QStringLiteral("assets")).toArray();
        const QString wantedName = platformAssetName();
        QString downloadUrl;

        for (const QJsonValue &value : assets) {
            const QJsonObject asset = value.toObject();
            if (asset.value(QStringLiteral("name")).toString() == wantedName) {
                downloadUrl = asset.value(QStringLiteral("browser_download_url")).toString();
                break;
            }
        }

        if (downloadUrl.isEmpty()) {
            emit logMessage(QStringLiteral(
                "Could not find a yt-dlp release asset named \"%1\".")
                                 .arg(wantedName));
            emit finished(false);
            return;
        }

        emit logMessage(QStringLiteral("Found yt-dlp release, downloading..."));
        emit progress(15);
        downloadAsset(QUrl(downloadUrl));
    });
}

void DependencyChecker::downloadAsset(const QUrl &url)
{
    QNetworkRequest request{url};
    request.setHeader(QNetworkRequest::UserAgentHeader,
                       QCoreApplication::applicationName().isEmpty()
                           ? QStringLiteral("UTube_DownLoader")
                           : QCoreApplication::applicationName());
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                          QNetworkRequest::NoLessSafeRedirectPolicy);

    m_reply = m_network.get(request);

    connect(m_reply, &QNetworkReply::downloadProgress, this,
            [this](qint64 received, qint64 total) {
                if (total <= 0)
                    return;
                // Map the download itself onto the 15-95% portion of overall progress.
                const int pct = 15 + static_cast<int>((received * 80) / total);
                emit progress(pct);
            });

    connect(m_reply, &QNetworkReply::finished, this, [this]() {
        QNetworkReply *reply = m_reply;
        m_reply = nullptr;
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit logMessage(QStringLiteral("Failed to download yt-dlp: %1")
                                 .arg(reply->errorString()));
            emit finished(false);
            return;
        }

        const QByteArray data = reply->readAll();
        const QString targetPath = ytDlpPath();
        const QDir targetDir = QFileInfo(targetPath).dir();

        if (!targetDir.exists() && !targetDir.mkpath(QStringLiteral("."))) {
            emit logMessage(QStringLiteral("Could not create directory %1")
                                 .arg(targetDir.absolutePath()));
            emit finished(false);
            return;
        }

        QFile file(targetPath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            emit logMessage(QStringLiteral("Could not write to %1: %2")
                                 .arg(targetPath, file.errorString()));
            emit finished(false);
            return;
        }

        file.write(data);
        file.close();

        emit logMessage(QStringLiteral("yt-dlp downloaded to %1").arg(targetPath));
        emit progress(95);

        installPermissions();
        ensureJsRuntime();
    });
}

void DependencyChecker::installPermissions()
{
    const QString path = ytDlpPath();
    QFile file(path);

    QFileDevice::Permissions perms = file.permissions();
    perms |= QFileDevice::ExeOwner | QFileDevice::ExeGroup | QFileDevice::ExeOther;

    if (!file.setPermissions(perms)) {
        emit logMessage(QStringLiteral("Warning: could not mark %1 as executable.").arg(path));
        return;
    }

    emit logMessage(QStringLiteral("yt-dlp is now executable."));
}

void DependencyChecker::updateYtDlp()
{
    const QString exe = locateYtDlp();
    if (exe.isEmpty()) {
        ensureJsRuntime();
        return;
    }

    // Self-update only works on the standalone binary we downloaded. A copy
    // installed by a package manager has to be updated by that package manager.
    if (QFileInfo(exe).absoluteFilePath() != QFileInfo(ytDlpPath()).absoluteFilePath()) {
        emit logMessage(QStringLiteral(
            "yt-dlp at %1 is not managed by this app; update it with your package "
            "manager (e.g. sudo zypper update yt-dlp).").arg(exe));
        ensureJsRuntime();
        return;
    }

    emit logMessage(QStringLiteral("Checking for yt-dlp updates (%1 channel)...")
                        .arg(QLatin1String(kYtDlpUpdateChannel)));

    auto *proc = new QProcess(this);
    proc->setProcessChannelMode(QProcess::MergedChannels);

    // Don't let a dead network hold up startup forever.
    QTimer::singleShot(kUpdateTimeoutMs, proc, [proc]() {
        if (proc->state() != QProcess::NotRunning) {
            proc->setProperty("timedOut", true);
            proc->kill();
        }
    });

    // FailedToStart is not followed by finished(), so it continues on its own.
    connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        proc->deleteLater();
        emit logMessage(QStringLiteral("Could not run yt-dlp to check for updates."));
        ensureJsRuntime();
    });

    connect(proc, &QProcess::finished, this,
            [this, proc](int exitCode, QProcess::ExitStatus status) {
                const QString output = QString::fromLocal8Bit(proc->readAll());
                const bool timedOut = proc->property("timedOut").toBool();
                proc->deleteLater();

                for (const QString &line : output.split(QLatin1Char('\n'), Qt::SkipEmptyParts))
                    emit logMessage(line.trimmed());

                if (timedOut)
                    emit logMessage(QStringLiteral("yt-dlp update check timed out; continuing."));
                else if (status != QProcess::NormalExit || exitCode != 0)
                    emit logMessage(QStringLiteral(
                        "yt-dlp update check failed (exit code %1); continuing with the "
                        "installed version.").arg(exitCode));

                ensureJsRuntime();
            });

    proc->start(exe, {QStringLiteral("--update-to"), QLatin1String(kYtDlpUpdateChannel)});
}

// ---------------------------------------------------------------------------
// Node.js (JavaScript runtime for yt-dlp) auto-install. Linux only.
//
// Downloads the latest LTS tarball from nodejs.org, verifies its SHA-256,
// unpacks it under ~/.local/share/UTube_DownLoader/node and symlinks
// ~/.local/bin/node to it. No root required. Any failure here is non-fatal.
// ---------------------------------------------------------------------------

QString DependencyChecker::nodePlatformTag()
{
#if defined(Q_OS_LINUX)
    const QString arch = QSysInfo::currentCpuArchitecture();
    if (arch == QLatin1String("x86_64"))
        return QStringLiteral("linux-x64");
    if (arch == QLatin1String("arm64") || arch == QLatin1String("aarch64"))
        return QStringLiteral("linux-arm64");
#endif
    return QString();
}

QString DependencyChecker::nodeInstallDir()
{
    return QDir::homePath() + QStringLiteral("/.local/share/UTube_DownLoader/node");
}

void DependencyChecker::nodeStageFailed(const QString &reason)
{
    emit logMessage(QStringLiteral("Node.js install failed: %1").arg(reason));
    emit logMessage(QStringLiteral(
        "You can install it manually instead: sudo zypper install nodejs-default"));
    finishCheck();   // non-fatal: finishCheck() adds the "no JS runtime" warning
}

void DependencyChecker::ensureJsRuntime()
{
    const JsRuntime js = locateJsRuntime();
    if (!js.name.isEmpty()) {
        emit logMessage(QStringLiteral("JavaScript runtime found: %1").arg(js.name));
        finishCheck();
        return;
    }

    if (nodePlatformTag().isEmpty()) {
        emit logMessage(QStringLiteral(
            "No JavaScript runtime found, and automatic Node.js install is not "
            "supported on this platform/architecture."));
        finishCheck();
        return;
    }

    emit logMessage(QStringLiteral("No JavaScript runtime found, installing Node.js (LTS)..."));
    emit progress(0);
    fetchNodeIndex();
}

void DependencyChecker::fetchNodeIndex()
{
    emit logMessage(QStringLiteral("Looking up latest Node.js LTS release..."));

    m_reply = m_network.get(
        makeRequest(QUrl(QString::fromLatin1(kNodeDistUrl) + QStringLiteral("/index.json"))));

    connect(m_reply, &QNetworkReply::finished, this, [this]() {
        QNetworkReply *reply = m_reply;
        m_reply = nullptr;
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            nodeStageFailed(reply->errorString());
            return;
        }

        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        if (!doc.isArray()) {
            nodeStageFailed(QStringLiteral("unexpected response from nodejs.org"));
            return;
        }

        // index.json is newest-first. "lts" is a codename string for LTS
        // releases and the boolean false otherwise.
        const QString tag = nodePlatformTag();
        QString version;
        for (const QJsonValue &v : doc.array()) {
            const QJsonObject o = v.toObject();
            if (!o.value(QStringLiteral("lts")).isString())
                continue;
            if (!o.value(QStringLiteral("files")).toArray().contains(QJsonValue(tag)))
                continue;
            version = o.value(QStringLiteral("version")).toString();
            break;
        }

        if (version.isEmpty()) {
            nodeStageFailed(QStringLiteral("no LTS build found for %1").arg(tag));
            return;
        }

        emit logMessage(QStringLiteral("Latest Node.js LTS is %1.").arg(version));
        emit progress(3);
        fetchNodeChecksums(version);
    });
}

void DependencyChecker::fetchNodeChecksums(const QString &version)
{
    const QString archiveName =
        QStringLiteral("node-%1-%2.tar.xz").arg(version, nodePlatformTag());
    const QString base = QString::fromLatin1(kNodeDistUrl) + QLatin1Char('/') + version;

    m_reply = m_network.get(makeRequest(QUrl(base + QStringLiteral("/SHASUMS256.txt"))));

    connect(m_reply, &QNetworkReply::finished, this, [this, archiveName, base]() {
        QNetworkReply *reply = m_reply;
        m_reply = nullptr;
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            nodeStageFailed(QStringLiteral("could not fetch checksums: %1")
                                .arg(reply->errorString()));
            return;
        }

        // Lines look like: "<sha256>  node-v22.x.x-linux-x64.tar.xz"
        QByteArray expected;
        const QString text = QString::fromUtf8(reply->readAll());
        for (const QString &line : text.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            const QStringList parts = line.simplified().split(QLatin1Char(' '));
            if (parts.size() == 2 && parts.at(1) == archiveName) {
                expected = parts.at(0).toLatin1().toLower();
                break;
            }
        }

        if (expected.isEmpty()) {
            nodeStageFailed(QStringLiteral("no checksum listed for %1").arg(archiveName));
            return;
        }

        emit logMessage(QStringLiteral("Downloading %1 ...").arg(archiveName));
        downloadNodeArchive(archiveName, QUrl(base + QLatin1Char('/') + archiveName), expected);
    });
}

void DependencyChecker::downloadNodeArchive(const QString &archiveName,
                                            const QUrl &url,
                                            const QByteArray &expectedSha256)
{
    m_reply = m_network.get(makeRequest(url));

    connect(m_reply, &QNetworkReply::downloadProgress, this,
            [this](qint64 received, qint64 total) {
                if (total <= 0)
                    return;
                emit progress(5 + static_cast<int>((received * 85) / total)); // 5-90%
            });

    connect(m_reply, &QNetworkReply::finished, this, [this, archiveName, expectedSha256]() {
        QNetworkReply *reply = m_reply;
        m_reply = nullptr;
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            nodeStageFailed(QStringLiteral("download failed: %1").arg(reply->errorString()));
            return;
        }

        const QByteArray data = reply->readAll();
        const QByteArray actual =
            QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex();
        if (actual != expectedSha256) {
            nodeStageFailed(QStringLiteral("checksum mismatch, discarding download"));
            return;
        }
        emit logMessage(QStringLiteral("Checksum verified."));

        const QString installDir = nodeInstallDir();
        if (!QDir().mkpath(installDir)) {
            nodeStageFailed(QStringLiteral("could not create %1").arg(installDir));
            return;
        }

        const QString archivePath = installDir + QLatin1Char('/') + archiveName;
        QFile file(archivePath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            nodeStageFailed(QStringLiteral("could not write %1: %2")
                                .arg(archivePath, file.errorString()));
            return;
        }
        file.write(data);
        file.close();

        emit progress(92);
        extractNodeArchive(archivePath, archiveName);
    });
}

void DependencyChecker::extractNodeArchive(const QString &archivePath,
                                           const QString &archiveName)
{
    const QString tar = QStandardPaths::findExecutable(QStringLiteral("tar"));
    if (tar.isEmpty()) {
        QFile::remove(archivePath);
        nodeStageFailed(QStringLiteral("'tar' was not found (sudo zypper install tar xz)"));
        return;
    }

    QString baseName = archiveName;
    baseName.chop(QStringLiteral(".tar.xz").size());
    const QString installDir = nodeInstallDir();
    const QString folder = installDir + QLatin1Char('/') + baseName;

    // Clear out any half-finished earlier attempt.
    QDir(folder).removeRecursively();

    emit logMessage(QStringLiteral("Extracting Node.js..."));

    auto *proc = new QProcess(this);

    connect(proc, &QProcess::errorOccurred, this,
            [this, proc, archivePath](QProcess::ProcessError error) {
                if (error != QProcess::FailedToStart)
                    return;   // other errors are followed by finished()
                proc->deleteLater();
                QFile::remove(archivePath);
                nodeStageFailed(QStringLiteral("could not start tar"));
            });

    connect(proc, &QProcess::finished, this,
            [this, proc, archivePath, folder](int exitCode, QProcess::ExitStatus status) {
                const QString err =
                    QString::fromLocal8Bit(proc->readAllStandardError()).trimmed();
                proc->deleteLater();
                QFile::remove(archivePath);

                if (status != QProcess::NormalExit || exitCode != 0) {
                    nodeStageFailed(QStringLiteral("extraction failed (is 'xz' installed?) %1")
                                        .arg(err));
                    return;
                }

                const QString nodeBin = folder + QStringLiteral("/bin/node");
                if (!QFileInfo(nodeBin).isExecutable()) {
                    nodeStageFailed(QStringLiteral("%1 is missing or not executable")
                                        .arg(nodeBin));
                    return;
                }

                // Expose it as ~/.local/bin/node, where locateJsRuntime() looks.
                const QString binDir = QDir::homePath() + QStringLiteral("/.local/bin");
                QDir().mkpath(binDir);
                const QString link = binDir + QStringLiteral("/node");

                if (QFileInfo(link).isSymLink())
                    QFile::remove(link);   // stale or dangling symlink from before

                if (!QFile::link(nodeBin, link)) {
                    nodeStageFailed(QStringLiteral("could not create symlink %1").arg(link));
                    return;
                }

                emit logMessage(QStringLiteral("Node.js installed: %1").arg(link));
                emit progress(95);
                finishCheck();
            });

    proc->start(tar, {QStringLiteral("-xJf"), archivePath,
                      QStringLiteral("-C"), installDir});
}
