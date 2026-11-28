#ifndef DEPENDENCYCHECKER_H
#define DEPENDENCYCHECKER_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>

class DependencyChecker : public QObject
{
    Q_OBJECT

public:

    explicit DependencyChecker(QObject *parent = nullptr);

    // Kicks off the whole dependency check. Asynchronous: results arrive via
    // logMessage()/progress() as things happen, and finished() at the end.
    void check();

    // Full path to a usable yt-dlp executable: prefers the copy in
    // ~/.local/bin, falls back to PATH. Returns an empty string if yt-dlp
    // can't be found anywhere. Safe to call from any thread.
    static QString locateYtDlp();

    // Full path to a usable ffmpeg executable (PATH only), or empty if not found.
    static QString locateFfmpeg();

    struct JsRuntime {
        QString name;   // "deno", "node" or "bun"
        QString path;
    };

    // Finds a JavaScript runtime that yt-dlp can use for YouTube extraction.
    // Returns an empty name if none is found.
    static JsRuntime locateJsRuntime();

signals:

    void logMessage(const QString &message);

    void finished(bool success);

    void progress(int percent);

private:

    bool ytDlpExists() const;

    bool ffmpegExists() const;

    void downloadYtDlp();

    // Fetches the "latest release" JSON from the GitHub API to find the
    // download URL for the asset matching the current platform.
    void fetchLatestReleaseInfo();

    // Downloads the actual binary asset once its URL is known.
    void downloadAsset(const QUrl &url);

    void installPermissions();

    // Name of the release asset to look for, based on the platform this was
    // compiled for (e.g. "yt-dlp_linux", "yt-dlp.exe", "yt-dlp_macos").
    static QString platformAssetName();

    QString ytDlpPath() const;

    // Runs the ffmpeg check and emits finished(); called once yt-dlp is
    // confirmed to be present (either it already existed, or we just
    // finished downloading it).
    void finishCheck();

    // Runs "yt-dlp -U" if the yt-dlp in use is the copy this app manages
    // (~/.local/bin). Never fatal; always continues on to ensureJsRuntime().
    void updateYtDlp();

    // Node.js (JavaScript runtime for yt-dlp) auto-install, Linux only.
    void ensureJsRuntime();
    void fetchNodeIndex();
    void fetchNodeChecksums(const QString &version);
    void downloadNodeArchive(const QString &archiveName, const QUrl &url,
                             const QByteArray &expectedSha256);
    void extractNodeArchive(const QString &archivePath, const QString &archiveName);
    void nodeStageFailed(const QString &reason);

    static QString nodePlatformTag();   // "linux-x64", "linux-arm64" or empty
    static QString nodeInstallDir();

private:

    QNetworkAccessManager m_network;

    QNetworkReply *m_reply = nullptr;
};

#endif // DEPENDENCYCHECKER_H
