#ifndef INFODIALOGS_H
#define INFODIALOGS_H

#include <QDialog>
#include <QStringList>

class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QProcess;

// Help > About Me
// Shows the circular photo plus the contents of an editable aboutme.html.
class AboutMeDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AboutMeDialog(QWidget *parent = nullptr);

private:
    QString m_filePath;
};

// Help > About UTube Downloader
class AboutDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AboutDialog(QWidget *parent = nullptr);
};

// Help > Personal Links (with circular photo)
class LinksDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LinksDialog(QWidget *parent = nullptr);
};

// Help > Supported Sites
// Lists the sites yt-dlp can download from (yt-dlp --list-extractors), loaded in
// the background, with a filter box.
class SupportedSitesDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SupportedSitesDialog(QWidget *parent = nullptr);
    ~SupportedSitesDialog() override;

private:
    void applyFilter();

    QLineEdit *m_filter = nullptr;
    QPlainTextEdit *m_view = nullptr;
    QLabel *m_status = nullptr;
    QProcess *m_proc = nullptr;
    QStringList m_lines;
};

#endif // INFODIALOGS_H
