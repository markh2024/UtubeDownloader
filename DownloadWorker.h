#ifndef DOWNLOADWORKER_H
#define DOWNLOADWORKER_H

#include <QObject>
#include <QProcess>
#include <QString>
#include <atomic>

class DownloadWorker : public QObject
{
    Q_OBJECT

public:
    enum class DownloadFormat {
        // Audio only (extracted)
        MP3,
        M4A,
        WAV,
        // Complete video + audio
        VideoBest,
        Video1080,
        Video720,
        Video480,
        // Video stream only, no audio
        VideoOnlyBest,
        VideoOnly1080,
        VideoOnly720,
        VideoOnly480
    };

    explicit DownloadWorker(QString url,
                            QString outputDir,
                            bool isPlaylist,
                            DownloadFormat format,
                            QObject *parent = nullptr);

    ~DownloadWorker() override;

    // Optional: authenticate to YouTube via a browser profile or a
    // cookies.txt file (needed for age-restricted videos). Call before the
    // worker is started.
    void setCookiesFromBrowser(const QString &browser) { m_cookiesBrowser = browser; }
    void setCookiesFile(const QString &path)           { m_cookiesFile = path; }

public slots:
    void start();
    void cancel();

signals:
    void logMessage(const QString &message);
    void progress(int percent);
    void finished(bool success, const QString &message);

private slots:
    void onReadyReadStandardOutput();
    void onReadyReadStandardError();
    void onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onProcessErrorOccurred(QProcess::ProcessError error);

private:
    void handleOutputLine(const QString &line);

private:
    QString m_url;
    QString m_outputDir;
    bool m_isPlaylist = false;
    DownloadFormat m_format = DownloadFormat::MP3;

    QProcess *m_process = nullptr;
    std::atomic_bool m_canceled{false};

    QString m_stderrTail;
    bool m_drmDetected = false;

    QString m_cookiesBrowser;
    QString m_cookiesFile;

    int m_currentItem = 1;
    int m_totalItems = 1;
};

#endif // DOWNLOADWORKER_H
