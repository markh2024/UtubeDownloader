# UTube Downloader

<p align="center"><img src="GUI.png" ></p>





A Qt 6 desktop application that provides a graphical front end for [`yt-dlp`](https://github.com/yt-dlp/yt-dlp). It supports audio extraction, complete video downloads, video-only downloads, playlist handling, browser-cookie authentication, progress reporting, cancellation, and dependency checks.

<p align="center"><img src="dialog.png" ></p>

> **Project note:** This document describes the source files in the supplied `UtubeDownLoader` archive. The archive also contains a generated `build/` directory and a `Patches/` copy of several source files. Build from the source tree, not from the archived build output.
>
> **Important resource-file check:** the supplied `resources.qrc` refers to `resources/me_circle.png` and `resources/aboutme.html`, while the archive contains `me_circle.png` and `aboutme.html` at the project root and does not contain a `resources/` directory. Before a clean build, either create `resources/` and move/copy those files into it, or update the paths in `resources.qrc`. The resource aliases used by the C++ code are `:/images/me_circle.png` and `:/text/aboutme.html`; preserve those aliases.

---

## Contents

- [Features](#features)
- [Application architecture](#application-architecture)
- [Class diagram](#class-diagram)
- [Interaction diagrams](#interaction-diagrams)
- [Download workflow](#download-workflow)
- [Requirements and libraries](#requirements-and-libraries)
- [Setup on openSUSE Tumbleweed](#setup-on-opensuse-tumbleweed)
- [Build and compile](#build-and-compile)
- [Run the application](#run-the-application)
- [Application operation](#application-operation)
- [Detailed source-code guide](#detailed-source-code-guide)
- [Dependency management](#dependency-management)
- [Output formats and yt-dlp arguments](#output-formats-and-yt-dlp-arguments)
- [Threading and signal/slot design](#threading-and-signalslot-design)
- [Troubleshooting](#troubleshooting)
- [Security, privacy and responsible use](#security-privacy-and-responsible-use)
- [Project structure](#project-structure)

---

## Features

### Download formats

The Download menu provides three groups of output choices.

| Group | Choices | Behaviour |
|---|---|---|
| Audio only | MP3, M4A, WAV | Extracts audio using yt-dlp's `-x` option. MP3 and M4A request quality setting `0`; WAV does not receive that quality argument. |
| Video + audio | Best quality, 1080p, 720p, 480p | Selects a video stream and audio stream, where available, and requests MP4 as the merged output container. |
| Video only | Best quality, 1080p, 720p, 480p | Selects a video stream without audio. The output filename receives the `_video-only` suffix to reduce filename collisions with complete video downloads. |

The resolution choices are upper limits (`height<=1080`, `height<=720`, or `height<=480`), not guarantees that the source provides that exact resolution.

### Other application features

- Single-video or playlist mode.
- Destination-folder selection and automatic creation of a missing destination directory.
- Browser-cookie selection for Firefox, Chrome, Chromium, Brave, Edge, Vivaldi and Opera.
- Custom browser/profile specification and direct `cookies.txt` selection.
- Clipboard monitoring that recognises common YouTube URL forms and fills the URL field.
- Opens YouTube in the system's default browser.
- Download progress and a scrolling log.
- Cancellation using process termination, followed by a forced kill if the process does not stop.
- Startup dependency check for `yt-dlp` and FFmpeg.
- Automatic download of the standalone `yt-dlp` executable if one cannot be found.
- Update check for the application-managed `yt-dlp` copy.
- JavaScript runtime detection and a Linux Node.js LTS installation path.
- Help dialogs for About Me, About UTube Downloader, Personal Links, Supported Sites and About Qt.
- Dark application palette using Qt's Fusion style.

---

## Application architecture

The program is divided into four main responsibilities:

1. **Application startup and presentation** — `main.cpp` creates the Qt application, applies the dark theme and displays `MainWindow`.
2. **Main-window coordination** — `mainwindow.cpp/.h` handles user input, menus, validation, UI state, dependency-check results and download-worker lifetime.
3. **External dependency management** — `DependencyChecker.cpp/.h` locates or obtains `yt-dlp`, checks FFmpeg, checks for a JavaScript runtime and can install Node.js on supported Linux architectures.
4. **Download execution** — `DownloadWorker.cpp/.h` constructs the `yt-dlp` command, starts it with `QProcess`, parses its output, reports progress and handles cancellation and errors.

`InfoDialogs.cpp/.h` contains the separate Help dialogs. `mainwindow.ui` describes the main window's widget layout, while `resources.qrc` embeds image and HTML resources into the executable.

The application does **not** implement YouTube extraction itself. It launches the external `yt-dlp` program and interprets its output. FFmpeg performs media processing such as audio extraction and stream merging.

---

## Class diagram

The following diagram represents the principal classes and their relationships as implemented in the supplied source.

```mermaid
classDiagram
    direction TB

    class QApplication
    class QMainWindow
    class QObject
    class QDialog
    class QThread
    class QProcess
    class QNetworkAccessManager

    class MainWindow {
        -Ui::MainWindow* ui
        -DependencyChecker* m_depChecker
        -QThread m_downloadThread
        -DownloadWorker* m_downloadWorker
        -QMenu* m_downloadMenu
        -QString m_cookiesBrowser
        -QString m_cookiesFile
        -DownloadFormat m_downloadFormat
        +MainWindow(QWidget*)
        +~MainWindow()
        +cancelDownloadRequested()
        -startDependencyCheck()
        -onBtnDownLoadClicked()
        -onBtnCancelClicked()
        -onDownloadFinished(bool, QString)
        -onDependencyFinished(bool)
        -setDownloadUiRunning(bool)
    }

    class DependencyChecker {
        -QNetworkAccessManager m_network
        -QNetworkReply* m_reply
        +check()
        +locateYtDlp() QString$
        +locateFfmpeg() QString$
        +locateJsRuntime() JsRuntime$
        +logMessage(QString)
        +progress(int)
        +finished(bool)
        -downloadYtDlp()
        -fetchLatestReleaseInfo()
        -downloadAsset(QUrl)
        -updateYtDlp()
        -ensureJsRuntime()
        -fetchNodeIndex()
        -fetchNodeChecksums(QString)
        -downloadNodeArchive(QString, QUrl, QByteArray)
        -extractNodeArchive(QString, QString)
        -finishCheck()
    }

    class DownloadWorker {
        -QString m_url
        -QString m_outputDir
        -bool m_isPlaylist
        -DownloadFormat m_format
        -QProcess* m_process
        -atomic_bool m_canceled
        -QString m_stderrTail
        -bool m_drmDetected
        -QString m_cookiesBrowser
        -QString m_cookiesFile
        +start()
        +cancel()
        +setCookiesFromBrowser(QString)
        +setCookiesFile(QString)
        +logMessage(QString)
        +progress(int)
        +finished(bool, QString)
        -handleOutputLine(QString)
        -onReadyReadStandardOutput()
        -onReadyReadStandardError()
        -onProcessFinished(int, ExitStatus)
        -onProcessErrorOccurred(ProcessError)
    }

    class DownloadFormat {
        <<enumeration>>
        MP3
        M4A
        WAV
        VideoBest
        Video1080
        Video720
        Video480
        VideoOnlyBest
        VideoOnly1080
        VideoOnly720
        VideoOnly480
    }

    class AboutMeDialog {
        +AboutMeDialog(QWidget*)
        -QString m_filePath
    }

    class AboutDialog {
        +AboutDialog(QWidget*)
    }

    class LinksDialog {
        +LinksDialog(QWidget*)
    }

    class SupportedSitesDialog {
        -QLineEdit* m_filter
        -QPlainTextEdit* m_view
        -QLabel* m_status
        -QProcess* m_proc
        -QStringList m_lines
        +SupportedSitesDialog(QWidget*)
        +~SupportedSitesDialog()
        -applyFilter()
    }

    class Ui_MainWindow {
        +setupUi(QWidget*)
    }

    QApplication --> MainWindow : creates
    MainWindow --|> QMainWindow
    DependencyChecker --|> QObject
    DownloadWorker --|> QObject
    AboutMeDialog --|> QDialog
    AboutDialog --|> QDialog
    LinksDialog --|> QDialog
    SupportedSitesDialog --|> QDialog

    MainWindow *-- Ui_MainWindow : owns UI wrapper
    MainWindow o-- DependencyChecker : creates during startup
    MainWindow o-- DownloadWorker : creates per download
    MainWindow *-- QThread : owns download thread
    DownloadWorker *-- QProcess : runs yt-dlp
    DependencyChecker *-- QNetworkAccessManager : async HTTP requests
    MainWindow ..> AboutMeDialog : opens
    MainWindow ..> AboutDialog : opens
    MainWindow ..> LinksDialog : opens
    MainWindow ..> SupportedSitesDialog : opens
    DownloadWorker ..> DownloadFormat : uses
```

`DownloadFormat` is an enumeration nested inside `DownloadWorker`; it is shown separately in the diagram to make the available format values easier to read. `Ui_MainWindow` is generated by Qt's UI build tooling from `mainwindow.ui`.

---

## Interaction diagrams

### 1. Application startup and dependency check

The dependency checker runs asynchronously through Qt's network and process facilities. The Start button remains disabled until the checker reports success. FFmpeg is mandatory for the application's enabled download workflow. A JavaScript runtime is recommended by current yt-dlp extraction requirements but its absence is reported as a warning rather than a fatal dependency failure.

```mermaid
sequenceDiagram
    autonumber
    actor User
    participant App as QApplication
    participant Main as MainWindow
    participant Checker as DependencyChecker
    participant GitHub as GitHub Releases API
    participant Node as nodejs.org
    participant FS as Local filesystem

    User->>App: Launch application
    App->>Main: Construct MainWindow
    Main->>Main: Build menus and connect UI signals
    Main->>Main: Disable Start and Cancel
    Main->>Checker: Create and call check()
    Checker->>FS: Search ~/.local/bin and PATH for yt-dlp

    alt yt-dlp already found
        Checker-->>Main: Log "yt-dlp found"
        Checker->>Checker: updateYtDlp()
        alt App-managed yt-dlp executable
            Checker->>Checker: Run yt-dlp --update-to stable
        else Package-managed/PATH executable
            Checker-->>Main: Log package-manager update advice
        end
    else yt-dlp not found
        Checker->>GitHub: Request latest release JSON
        GitHub-->>Checker: Release assets
        Checker->>GitHub: Download matching platform binary
        GitHub-->>Checker: Binary data
        Checker->>FS: Save under ~/.local/bin
        Checker->>FS: Set executable permissions
    end

    Checker->>FS: Search for deno, node or bun
    alt JavaScript runtime found
        Checker-->>Main: Log runtime found
    else No runtime found on supported Linux architecture
        Checker->>Node: Read Node.js LTS index and SHA256 list
        Node-->>Checker: Version metadata and checksum
        Checker->>Node: Download Node.js archive
        Node-->>Checker: Archive data
        Checker->>Checker: Verify SHA-256
        Checker->>FS: Extract under ~/.local/share/UTube_DownLoader/node
        Checker->>FS: Link ~/.local/bin/node
    else Runtime installation unsupported or fails
        Checker-->>Main: Non-fatal runtime warning
    end

    Checker->>FS: Search PATH for ffmpeg
    alt FFmpeg found
        Checker-->>Main: finished(true)
        Main->>Main: Enable Start button
        Main-->>User: Ready to download
    else FFmpeg missing
        Checker-->>Main: finished(false)
        Main->>Main: Keep Start disabled
        Main-->>User: Show missing dependency status
    end
```

### 2. Starting and completing a download

The GUI thread validates the user's choices and creates a worker object. The worker is moved to the dedicated `QThread`; its `QProcess` then launches yt-dlp. Worker signals report logs, progress and the final result back to the main window.

```mermaid
sequenceDiagram
    autonumber
    actor User
    participant Main as MainWindow (GUI thread)
    participant Thread as QThread
    participant Worker as DownloadWorker
    participant YTDLP as yt-dlp process
    participant FFmpeg

    User->>Main: Select format, URL, folder and playlist mode
    User->>Main: Press Start
    Main->>Main: Validate URL and destination
    Main->>Worker: Construct with download settings
    Main->>Worker: Set cookie source/file
    Main->>Worker: moveToThread(download thread)
    Main->>Main: Disable editable controls
    Main->>Thread: start()
    Thread->>Worker: start() via QThread::started
    Worker->>Worker: Build yt-dlp arguments
    Worker->>YTDLP: QProcess::start(executable, arguments)
    YTDLP-->>Worker: stdout progress lines
    Worker->>Worker: Parse item and percentage
    Worker-->>Main: progress(int)
    Worker-->>Main: logMessage(QString)
    Main->>Main: Update progress bar and log

    opt Audio extraction or separate stream merging required
        YTDLP->>FFmpeg: Invoke FFmpeg as required by yt-dlp
        FFmpeg-->>YTDLP: Process media
    end

    YTDLP-->>Worker: Process finished
    Worker->>Worker: Check cancellation, exit status and errors
    Worker-->>Main: finished(success, message)
    Main->>Thread: quit()
    Main->>Thread: wait()
    Thread-->>Worker: Thread finished / deferred deletion
    Main->>Main: Clear worker pointer and restore controls
    Main-->>User: Display final status
```

### 3. Cancelling a download

Cancellation is requested through a signal because the worker lives in another thread. The worker marks the operation as cancelled and asks the process to terminate. If it remains active after two seconds, it is killed.

```mermaid
sequenceDiagram
    autonumber
    actor User
    participant Main as MainWindow
    participant Thread as Download QThread
    participant Worker as DownloadWorker
    participant Process as yt-dlp QProcess

    User->>Main: Press Cancel
    Main->>Worker: cancelDownloadRequested signal
    Note over Main,Worker: Cross-thread connection is queued
    Worker->>Worker: Set m_canceled = true
    Worker->>Process: terminate()
    alt Process exits within grace period
        Process-->>Worker: finished()
    else Process still running after 2 seconds
        Worker->>Process: kill()
        Process-->>Worker: finished()
    end
    Worker->>Worker: Detect m_canceled
    Worker-->>Main: finished(false, "Canceled by user.")
    Main->>Thread: quit() and wait()
    Main->>Main: Restore controls and show cancellation status
```

### 4. Browser-cookie selection

The Cookies menu stores the chosen browser or cookie-file path in `MainWindow`. Those values are copied into the worker before the worker thread starts.

```mermaid
sequenceDiagram
    autonumber
    actor User
    participant Main as MainWindow
    participant Dialog as Qt file/input dialog
    participant Worker as DownloadWorker
    participant YTDLP as yt-dlp

    User->>Main: Open Cookies menu
    alt Choose a supported browser
        User->>Main: Select Firefox / Chrome / Chromium / Brave / Edge / Vivaldi / Opera
        Main->>Main: Store browser identifier
    else Custom browser/profile
        Main->>Dialog: Request BROWSER[+KEYRING][:PROFILE]
        User->>Dialog: Enter browser specification
        Dialog-->>Main: Return specification
        Main->>Main: Store custom browser specification
    else cookies.txt file
        Main->>Dialog: Open file chooser
        User->>Dialog: Select cookies.txt
        Dialog-->>Main: Return file path
        Main->>Main: Store cookie-file path
    end
    User->>Main: Start download
    Main->>Worker: setCookiesFromBrowser() or setCookiesFile()
    Worker->>YTDLP: Add --cookies-from-browser or --cookies argument
```

---

## Download workflow

This flow chart shows the main download path, from user input through validation and worker execution to completion or cancellation.

```mermaid
flowchart TD
    A([Application starts]) --> B[Build main window and menus]
    B --> C[Check yt-dlp, JavaScript runtime and FFmpeg]
    C --> D{FFmpeg available?}
    D -- No --> E[Show dependency failure; Start remains disabled]
    D -- Yes --> F[Enable Start]
    F --> G[User enters URL and chooses destination]
    G --> H[User selects format, playlist mode and cookies]
    H --> I[Press Start]
    I --> J{URL and folder supplied?}
    J -- No --> K[Write validation message to log]
    K --> G
    J -- Yes --> L[Create DownloadWorker]
    L --> M[Move worker to download QThread]
    M --> N[Build yt-dlp command arguments]
    N --> O[Start yt-dlp using QProcess]
    O --> P{Cancel requested?}
    P -- Yes --> Q[Terminate process]
    Q --> R{Stopped within 2 seconds?}
    R -- No --> S[Kill process]
    R -- Yes --> T[Report cancelled]
    S --> T
    P -- No --> U[Read stdout and stderr]
    U --> V[Parse item count and download percentage]
    V --> W[Update log and progress bar]
    W --> X{yt-dlp process finished?}
    X -- No --> P
    X -- Yes --> Y{Exit successful?}
    Y -- Yes --> Z[Report complete; progress 100%]
    Y -- No --> AA{DRM detected?}
    AA -- Yes --> AB[Report DRM restriction]
    AA -- No --> AC[Report exit code and last ERROR line]
    Z --> AD[Stop thread and restore UI]
    T --> AD
    AB --> AD
    AC --> AD
    AD --> AE([Ready for next download])
```

---

## Requirements and libraries

### Build-time requirements

| Component | Purpose | Evidence in project |
|---|---|---|
| C++ compiler with C++17 support | Compiles the Qt/C++ source | CMake project is C++; `qt_standard_project_setup()` is used. |
| CMake 3.19 or newer | Configures and generates the build | `cmake_minimum_required(VERSION 3.19)`. |
| Qt 6.5 or newer | GUI framework and application runtime | `find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)`. |
| Qt 6 Network | HTTP requests for release metadata and downloads | `find_package(Qt6 REQUIRED COMPONENTS Network)` and `Qt6::Network` linkage. |
| Qt UI tools / AUTOUIC, MOC and resource compiler | Generates UI wrapper, meta-object code and embedded resources | `qt_standard_project_setup()`, `mainwindow.ui`, `Q_OBJECT`, and `resources.qrc`. |
| Make or Ninja | Executes the generated build | Selected by CMake. |

### Runtime requirements

| Component | Required? | Why |
|---|---|---|
| `yt-dlp` | Yes | Performs extraction and downloading from supported sites. The application searches for it and can download its standalone release binary. |
| FFmpeg (`ffmpeg`) | Yes for the application's ready state | Used by yt-dlp for audio extraction and media stream merging/conversion. The dependency checker fails if it cannot find `ffmpeg` on `PATH`. |
| JavaScript runtime (`deno`, `node` or `bun`) | Recommended | Recent yt-dlp YouTube extraction may use a JS runtime. The application warns if none is available. |
| `tar` and `xz` | Needed only for the automatic Linux Node.js installation path | Used to unpack the downloaded Node.js `.tar.xz` archive. |
| Network access | Needed for automatic dependency downloads and online extraction | Used for GitHub release lookup/download, Node.js download and yt-dlp's site extraction. |

### Qt modules and standard C++ facilities

| Library / module | How it is used |
|---|---|
| **Qt Core** | `QObject`, signals and slots, `QString`, `QStringList`, `QDir`, `QFile`, `QFileInfo`, `QStandardPaths`, `QDateTime`, `QTimer`, `QRegularExpression`, `QSysInfo`, `QCryptographicHash`, `QJsonDocument`, `QJsonArray` and related non-widget facilities. |
| **Qt Widgets** | Main window, menus, buttons, labels, line edits, progress bar, log view, dialogs, layouts, palettes and widget styling. |
| **Qt Network** | `QNetworkAccessManager`, `QNetworkRequest` and `QNetworkReply` for asynchronous HTTPS requests to GitHub and nodejs.org. |
| **Qt UI tools** | Converts `mainwindow.ui` into the generated `Ui::MainWindow` setup code. |
| **Qt Meta-Object Compiler (MOC)** | Generates signal/slot and runtime meta-object support for classes using `Q_OBJECT`. |
| **Qt Resource Compiler (RCC)** | Embeds the PNG and HTML files listed in `resources.qrc`. |
| **C++ standard library** | `std::atomic_bool` for cancellation state and `std::move` for efficient transfer of constructor arguments. |

### Why these libraries are used

- **Qt Widgets** provides a native desktop widget toolkit, so the project can build a conventional desktop interface without writing platform-specific windowing code.
- **Qt Core** provides the object model, event loop, strings, filesystem helpers, process handling, timers, JSON parsing and signal/slot communication used throughout the application.
- **Qt Network** avoids blocking the interface while release metadata and dependency binaries are being downloaded. Network replies are handled asynchronously.
- **QProcess** starts yt-dlp and helper programs as separate processes. This keeps the project independent of yt-dlp's Python internals and allows stdout, stderr, exit codes and cancellation to be handled explicitly.
- **QThread** keeps the download worker's process and output handling away from the GUI thread, allowing the interface to remain responsive during downloads.
- **CMake** provides a repeatable build configuration and integrates Qt's code-generation steps.

No separate third-party C++ library is declared in `CMakeLists.txt`. `yt-dlp`, FFmpeg and the JavaScript runtime are external runtime programs, not linked C++ libraries.

---

## Setup on openSUSE Tumbleweed

The project is a CMake/Qt 6 application. On openSUSE Tumbleweed, install the compiler, CMake, Qt 6 development files and runtime utilities.

A typical starting package set is:

```bash
sudo zypper refresh
sudo zypper install \
    gcc-c++ \
    cmake \
    make \
    qt6-base-devel \
    qt6-tools-devel \
    ffmpeg \
    tar \
    xz
```

Package names can change between Tumbleweed snapshots. If a package is not found, search the current repositories:

```bash
zypper search -s qt6-base-devel
zypper search -s qt6-tools-devel
zypper search -s ffmpeg
```

Check the installed tools:

```bash
c++ --version
cmake --version
pkg-config --modversion Qt6Core
pkg-config --modversion Qt6Widgets
pkg-config --modversion Qt6Network
ffmpeg -version
```

The CMake configuration specifically requests Qt 6.5 or later. If the installed Qt version is older, CMake configuration will fail.

### Optional JavaScript runtime

The application searches for `deno`, `node` and `bun`. On openSUSE, Node.js can be installed through the package manager if required:

```bash
sudo zypper install nodejs-default
```

The dependency checker can also attempt a user-local Node.js LTS installation on Linux x86-64 and ARM64 when no runtime is found. That installation is placed under:

```text
~/.local/share/UTube_DownLoader/node/
```

and exposed through:

```text
~/.local/bin/node
```

The automatic Node.js installation is non-fatal: if it fails, the application can still finish its dependency check, but yt-dlp may report that some formats are unavailable.

---

## Build and compile

### 1. Extract the source archive

If you have the original project archive:

```bash
tar -xzf UtubeDownLoader.tar.gz
cd UtubeDownLoader
```

If the source is already extracted, change to the directory containing `CMakeLists.txt`:

```bash
cd /path/to/UtubeDownLoader
```

### 2. Check the Qt resource paths

The supplied `resources.qrc` currently expects:

```text
resources/me_circle.png
resources/aboutme.html
```

The supplied archive instead places the two files at the project root. Correct this before a clean build. One way is:

```bash
mkdir -p resources
cp me_circle.png resources/me_circle.png
cp aboutme.html resources/aboutme.html
```

Alternatively, change the two `<file>` paths in `resources.qrc` to match the actual file locations. Do not change the aliases `images/me_circle.png` and `text/aboutme.html` unless you also update the corresponding resource paths in `InfoDialogs.cpp`.

### 3. Configure a clean build directory

It is best not to reuse the `build/` directory shipped inside an archive. Create a fresh one:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
```

For a Ninja build, if Ninja is installed:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
```

### 4. Compile

With the default Make generator:

```bash
cmake --build build --parallel
```

With Ninja:

```bash
cmake --build build
```

### 5. Run

```bash
./build/UTube_DownLoader
```

### 6. Optional install

The CMake file defines an install target and a Qt deployment script. To install to the configured prefix:

```bash
sudo cmake --install build
```

For a user-local installation, configure with a prefix under your home directory:

```bash
cmake -S . -B build \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$HOME/.local"
cmake --build build --parallel
cmake --install build
```

The deployment script is generated by Qt. Its actual deployment behaviour depends on the platform and Qt deployment support available in the build environment.

### Clean rebuild

If generated files or the build configuration become stale:

```bash
rm -rf build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

---

## Run the application

Launch from the project directory:

```bash
./build/UTube_DownLoader
```

On first launch the application checks for dependencies. The Start button remains disabled until the dependency check succeeds. Read the log area and dependency status label if the application does not become ready.

The application-managed yt-dlp executable is stored in:

```text
~/.local/bin/yt-dlp
```

The application checks that location first and then searches the normal executable `PATH`. It does not overwrite a package-managed yt-dlp installation; that installation should be updated with the operating system's package manager.

---

## Application operation

### Basic download

1. Paste a supported URL into **Enter URL**.
2. Choose the destination folder using **Choose Folder**.
3. Select **Single Track** or **Multi Track (playlist)**.
4. Open the **Download** menu and choose the required output format and quality.
5. Choose a cookie source from the **Cookies** menu if authentication is required.
6. Press **Start**.
7. Follow the progress bar and log output.
8. Press **Cancel** to request that the active download stop.

### Clipboard detection

The application listens for clipboard changes. When copied clipboard text matches one of the URL patterns recognised by the regular expression in `MainWindow::onClipboardChanged()`, the URL field is filled automatically.

The regular expression covers common forms including:

- `youtube.com/watch?...v=VIDEO_ID`
- `youtube.com/shorts/VIDEO_ID`
- `youtu.be/VIDEO_ID`
- optional `www.`, `music.` or `m.` subdomains
- optional omission of the `https://` prefix

The clipboard is not used to start a download automatically; the user must still press Start.

### Browser cookies

The Cookies menu provides:

- None
- Firefox (the default selection in the supplied code)
- Chrome
- Chromium
- Brave
- Edge
- Vivaldi
- Opera
- Custom browser/profile
- `cookies.txt` file

For the standard Firefox choice, the worker searches common Firefox profile roots for `cookies.sqlite` and selects the profile with the most recently modified cookie database (also considering its `-wal` file). It then passes that profile to yt-dlp.

The custom browser entry accepts yt-dlp's browser specification form:

```text
BROWSER[+KEYRING][:PROFILE]
```

Examples shown in the application include:

```text
firefox:/home/me/.mozilla/firefox/abcd1234.default-release
chrome+kwallet6
brave:/home/me/.config/BraveSoftware/Brave-Browser/Profile 1
```

A selected cookies file is passed to yt-dlp using `--cookies`. Browser authentication is passed using `--cookies-from-browser`.

Cookie access is sensitive: use only your own browser profile or a cookie file you are authorised to use. Do not share a `cookies.txt` file or publish it in source control.

### Supported Sites dialog

Help → Supported Sites runs:

```bash
yt-dlp --list-extractors
```

The command runs using `QProcess`. Its output is collected after completion and shown in a read-only text area. The filter box performs case-insensitive matching over the returned extractor names.

This is a list of yt-dlp extractors, not a guarantee that every individual video or site endpoint is currently downloadable.

---

## Detailed source-code guide

### `main.cpp` — application entry point and theme

`main.cpp` contains the program entry point and a private helper called `applyDarkTheme()`.

#### `main()`

The entry point:

1. Constructs `QApplication`, which owns the GUI event loop and application-wide widget services.
2. Sets the application name to `UTube_DownLoader`.
3. Applies the dark theme.
4. Constructs `MainWindow`.
5. Displays the main window.
6. Enters the Qt event loop with `QApplication::exec()`.

The event loop is important: it dispatches user input, timers, process notifications, network replies and queued signal/slot calls.

#### `applyDarkTheme()`

The function selects Qt's **Fusion** widget style and applies a `QPalette` with dark window, base, text, button, selection and disabled colours. It then applies a stylesheet for specific widget types and object names.

The stylesheet gives the Start button a blue appearance, the Cancel button a red-tinted appearance, and the log area a monospaced font. The theme is applied centrally rather than styling every widget individually in `MainWindow`.

### `mainwindow.ui` — visual layout

This is a Qt Designer XML form. It defines the main window and its initial widgets:

- URL label and URL line edit (`URLLineEdit`)
- Browse the Net button (`btnBrowseNet`)
- Destination label and path line edit (`line_EditPath`)
- Choose Folder button (`btnOpenFolder`)
- Single Track and Multi Track radio buttons
- Start and Cancel buttons
- Download format label
- Progress bar (`downloadStatus`)
- Dependency status label
- Read-only log (`logTextEdit`)
- Menu bar and status bar

The `.ui` file defines the widget layout and object names. Behaviour is connected in `mainwindow.cpp`; it is not implemented inside the UI XML.

CMake/Qt tooling generates `ui_mainwindow.h` from this file during the build. That generated file should not normally be edited by hand.

### `mainwindow.h` and `mainwindow.cpp` — user interface controller

`MainWindow` derives from `QMainWindow`. It coordinates the UI, dependency check and download worker.

#### Constructor

The constructor calls `ui->setupUi(this)` and then builds the application menus and log area:

- `createDownloadMenu()`
- `createCookiesMenu()`
- `setupLogArea()`
- `createHelpMenu()`

It initially disables Start and Cancel, connects the buttons and clipboard signal, then calls `startDependencyCheck()`.

This ordering prevents a user from starting a download before the required executable and FFmpeg checks have completed.

#### Destructor

If the download thread is still running, the destructor emits the cancellation signal, asks the thread to quit and waits for it. It then deletes the generated UI wrapper.

This is intended to avoid leaving the download process running after the main window is destroyed.

#### `createDownloadMenu()`

The Download menu is built programmatically. An exclusive `QActionGroup` ensures that only one output format is checked at a time, including across the three submenus.

Each action stores the corresponding `DownloadFormat` enum value in its data. It also stores a human-readable label in the `fullName` property. The default is Audio Only → MP3.

When an action is triggered, `selectDownloadFormat()` converts the stored value back to the enum and updates the format label, log and status bar.

#### `createCookiesMenu()`

This method builds an exclusive Cookies menu. It records the selected browser, custom browser specification or cookie-file path in `MainWindow` members.

If the user cancels the custom specification or file chooser, the previous menu choice is restored. When a new choice is made, the alternative cookie source is cleared so that the worker receives one active cookie method rather than conflicting settings.

#### `setupLogArea()`

The log is limited to 5,000 text blocks so that a long-running session does not allow the text widget to grow without bound.

The method also adds:

- Ctrl+L to clear the log.
- A right-click context menu with the standard text actions and Clear Log.
- A constrained dependency status label so long status text does not force the window wider.

#### `createHelpMenu()`

Creates the Help menu and opens the four application dialogs:

- `AboutMeDialog`
- `AboutDialog`
- `LinksDialog`
- `SupportedSitesDialog`

It also connects About Qt to Qt's standard application information dialog.

#### Dependency-check slots

- `startDependencyCheck()` creates a `DependencyChecker`, connects its log, progress and finished signals, then calls `check()`.
- `onDependencyLog()` appends the message to the log and displays a shortened one-line version in the status label and status bar.
- `onDependencyProgress()` updates the progress bar.
- `onDependencyFinished()` enables Start only when the checker reports success, updates the status text and schedules the checker for deletion using `deleteLater()`.

The helper `oneLine()` removes embedded newlines, simplifies whitespace and truncates long messages for the compact status areas. The complete message remains available in the log.

#### `onBtnDownLoadClicked()`

This is the main download-start slot.

It first refuses to start if the download thread is already running. It then reads the URL, destination path and playlist selection from the UI.

It validates that the URL and destination are non-empty. If either is missing, it writes an explanation to the log and status bar and returns without creating a worker.

For a valid request it:

1. Resets the progress bar.
2. Creates a parentless `DownloadWorker`. A parentless QObject is required before moving it to another thread.
3. Supplies the selected browser or cookie-file settings.
4. Moves the worker to `m_downloadThread`.
5. Connects thread start to `DownloadWorker::start()`.
6. Connects worker log, progress and finished signals to the main-window slots.
7. Connects the main-window cancellation signal to `DownloadWorker::cancel()`.
8. Connects thread completion to `deleteLater()` for the worker.
9. Disables controls that should not change during a download.
10. Starts the thread.

#### `onBtnCancelClicked()` and `onDownloadFinished()`

The Cancel slot emits `cancelDownloadRequested()` only if the thread is running.

When the worker emits `finished`, `onDownloadFinished()` quits and waits for the thread, clears the worker pointer, restores the UI, sets the final progress value and displays the final message. The worker is scheduled for deletion through the thread-finished connection.

#### UI state management

`setDownloadUiRunning(true)` disables the Start button, URL and destination inputs, playlist radio buttons, folder chooser and Download menu. It enables Cancel.

When the download ends, the reverse state is applied. This prevents the user from changing the selected format or destination while a worker is already using those values.

#### Browser and folder helpers

- `onBtnBrowseNetClicked()` asks the operating system to open YouTube in the default browser.
- `onBtnOpenFolderClicked()` opens a directory chooser, initially using the current destination or the system Music folder.
- `onClipboardChanged()` checks clipboard text against a YouTube URL regular expression and fills the URL field when it recognises a matching link. It does nothing while a download is active.

### `DependencyChecker.h` and `DependencyChecker.cpp` — dependency lifecycle

`DependencyChecker` derives from `QObject` and reports its work through three signals:

- `logMessage(QString)` — readable progress and diagnostic messages.
- `progress(int)` — a percentage for the progress bar.
- `finished(bool)` — whether the application has the dependencies required to enable downloading.

The class uses `QNetworkAccessManager` for asynchronous network operations. It does not need a separate worker thread for those operations because Qt delivers network completion through its event loop.

#### Locating executables

`locateYtDlp()` checks the application-managed executable under `~/.local/bin` first. If that is not usable, it searches the process `PATH` using `QStandardPaths::findExecutable()`.

`locateFfmpeg()` searches `PATH` for `ffmpeg`.

`locateJsRuntime()` searches for `deno`, `node` or `bun`. It also explicitly searches common user-local directories:

- `~/.deno/bin`
- `~/.bun/bin`
- `~/.local/bin`

The returned `JsRuntime` structure contains both the runtime name and its full path.

#### Initial check

`check()` looks for yt-dlp. If found, it proceeds to the update check. If not found, it begins downloading the latest release.

The release metadata is requested from:

```text
https://api.github.com/repos/yt-dlp/yt-dlp/releases/latest
```

The JSON response is inspected for the platform-specific asset name:

- Windows: `yt-dlp.exe`
- macOS: `yt-dlp_macos`
- Linux: `yt-dlp_linux`
- Other: `yt-dlp`

The selected binary is downloaded and written under `~/.local/bin`. On Unix-like systems, executable permissions are added.

#### Updating yt-dlp

`updateYtDlp()` runs the update command only if the executable found is the copy managed by this application. The update channel is set in the source to `stable`, and the command is:

```bash
yt-dlp --update-to stable
```

If the executable came from the system `PATH` rather than the application-managed location, the application does not replace it. It logs advice to use the operating system package manager.

The update process has a 60-second timeout. Failure or timeout is logged but is not fatal to the remaining dependency check.

#### JavaScript runtime and Node.js

If no runtime is detected, the checker attempts an automatic Node.js LTS installation only on Linux x86-64 and ARM64.

The process is:

1. Read Node.js `index.json`.
2. Find the newest LTS release with an archive for the current architecture.
3. Download `SHASUMS256.txt`.
4. Find the expected SHA-256 checksum for the selected archive.
5. Download the `.tar.xz` archive.
6. Calculate SHA-256 using `QCryptographicHash`.
7. Reject the archive if its checksum does not match.
8. Extract it with `tar`.
9. Confirm that the extracted `bin/node` exists and is executable.
10. Create `~/.local/bin/node` as a link to the extracted executable.

A failure in this optional Node.js installation path is non-fatal. The checker logs a manual installation suggestion and continues to the final FFmpeg check.

#### Final dependency decision

`finishCheck()` warns if no JavaScript runtime is present. It then checks FFmpeg.

- If FFmpeg is found, it emits `finished(true)`.
- If FFmpeg is missing, it emits `finished(false)`.

This is why the application may report a JavaScript warning but still become ready, while missing FFmpeg prevents the Start button from being enabled.

### `DownloadWorker.h` and `DownloadWorker.cpp` — download engine

`DownloadWorker` derives from `QObject`. It is designed to live in the download thread and controls a `QProcess` running yt-dlp.

#### Constructor and state

The constructor receives:

- URL
- output directory
- playlist flag
- selected `DownloadFormat`

It stores these values as members. Cookie configuration is supplied through `setCookiesFromBrowser()` or `setCookiesFile()` before the worker is started.

The worker also stores:

- `m_process` — the yt-dlp process.
- `m_canceled` — an atomic cancellation flag.
- `m_stderrTail` — a bounded tail of stderr for final error extraction.
- `m_drmDetected` — whether the DRM-specific message was detected.
- `m_currentItem` and `m_totalItems` — playlist progress accounting.

#### `start()` validation and output path

Before starting yt-dlp, `start()` checks that a URL and destination were provided. It creates the destination directory if necessary and verifies that yt-dlp can be located.

The normal output template is:

```text
DESTINATION/%(title)s.%(ext)s
```

For video-only output, the template becomes:

```text
DESTINATION/%(title)s_video-only.%(ext)s
```

The title and extension placeholders are expanded by yt-dlp.

#### Common yt-dlp arguments

The worker adds:

- `--newline` — asks yt-dlp to produce progress updates on separate lines, making parsing more predictable.
- `--restrict-filenames` — restricts output filename characters.
- `--yes-playlist` or `--no-playlist` — applies the selected playlist mode.
- `-o` plus the output template — sets the destination filename pattern.

If a JavaScript runtime is found, it adds:

```text
--js-runtimes NAME:FULL_PATH
```

If no runtime is found, the worker logs a warning that some formats may be missing.

#### Cookies

If a cookie file was selected, the worker adds:

```text
--cookies PATH
```

Otherwise, if a browser was selected, it adds:

```text
--cookies-from-browser BROWSER_SPEC
```

For the plain Firefox choice, `firefoxProfileWithCookies()` searches common profile locations and picks the profile with the newest cookie database timestamp. If it cannot find a profile, it lets yt-dlp perform its own Firefox profile discovery.

#### Format selection

The worker uses small local helper lambdas to build the yt-dlp format arguments.

**Complete video with audio** uses a selector of the form:

```text
bestvideo[height<=LIMIT]+bestaudio/best[height<=LIMIT]
```

The height filter is omitted for Best Quality. It requests:

```text
--merge-output-format mp4
```

**Video only** uses:

```text
bestvideo[height<=LIMIT][ext=mp4]/bestvideo[height<=LIMIT]
```

Again, the height filter is omitted for Best Quality.

**Audio only** uses:

```text
-x --audio-format CODEC
```

MP3 and M4A also request `--audio-quality 0`. WAV does not receive this extra quality argument.

The selected format is then followed by the supplied URL and the process is started with `QProcess`.

#### Reading output and reporting progress

The worker connects to `readyReadStandardOutput`, `readyReadStandardError`, `finished` and `errorOccurred`.

`onReadyReadStandardOutput()` reads complete lines and passes them to `handleOutputLine()`.

`handleOutputLine()` recognises two important patterns:

- `Downloading item N of TOTAL` — records playlist position and total item count.
- `[download] NN.N%` — calculates an overall playlist percentage.

For a playlist, overall progress is calculated as:

```text
((current item - 1) * 100 + current file percentage) / total items
```

The value is bounded below 100 until the process has actually completed. This prevents the progress bar from showing 100% while yt-dlp is still merging or finalising output.

Other standard-output lines are passed to the log.

`onReadyReadStandardError()` appends stderr to a rolling buffer capped at 2,000 characters, detects the explicit DRM-protected message and forwards stderr lines to the log.

#### Completion and error handling

`onProcessFinished()` handles four cases:

1. **Cancelled:** reports that the user cancelled the download.
2. **Successful normal exit with code 0:** sets progress to 100 and reports completion.
3. **DRM detected:** reports that the content is DRM-protected and cannot be downloaded by this application.
4. **Other failure:** reports the exit code and, when available, the last stderr line beginning with `ERROR:`.

`onProcessErrorOccurred()` handles `FailedToStart`, which can occur if the executable cannot be launched. Other process errors are expected to be followed by the process-finished path.

#### Cancellation

`cancel()` sets the atomic cancellation flag and calls `terminate()` on the active process. A single-shot two-second timer then checks whether the process is still running and calls `kill()` if necessary.

The cancellation flag is checked when the process finishes so that a terminated process is reported as a user cancellation rather than as an ordinary download error.

### `InfoDialogs.h` and `InfoDialogs.cpp` — Help dialogs

This module contains four independent dialogs.

#### `AboutMeDialog`

Displays the editable `aboutme.html` document in a `QTextBrowser`. The file lookup order is:

1. `aboutme.html` next to the executable.
2. The per-user Qt application configuration directory.
3. If neither exists, copy the embedded `:/text/aboutme.html` resource into the configuration directory.

The dialog includes an Edit File button when a writable external file is available. It opens the file using `QDesktopServices`, allowing the user to edit it with the system's default application. Changes appear when the dialog is reopened.

#### `AboutDialog`

Shows the application name, version, description, Qt version, project credits and a responsible-use notice. The current source constants identify version `1.0.0` and author `Mark`.

#### `LinksDialog`

Builds a list of personal links from the `kLinks` array. Each button opens its URL using `QDesktopServices`. The dialog also attempts to display the circular portrait embedded as `:/images/me_circle.png`.

#### `SupportedSitesDialog`

Runs `yt-dlp --list-extractors` using `QProcess`. It displays the returned extractor names and filters them as the user types. Its destructor kills and waits briefly for the process if the dialog is closed while the command is still running.

### `resources.qrc` — embedded resources

The Qt resource collection embeds files into the executable under stable resource aliases:

```text
:/images/me_circle.png
:/text/aboutme.html
```

The image is used by the personal/about dialogs. The HTML is used as the built-in fallback content for About Me.

The source archive's actual file placement does not currently match the `.qrc` file paths; see the resource-file note near the beginning of this README.

### `CMakeLists.txt` — build definition

The CMake file:

1. Requires CMake 3.19.
2. Declares a C++ project named `UTube_DownLoader`.
3. Finds Qt 6.5 Core and Widgets, plus Qt Network.
4. Calls `qt_standard_project_setup()` to enable the normal Qt build setup.
5. Defines the `UTube_DownLoader` executable and lists all source, header, UI and resource files.
6. Links Qt Core, Widgets and Network.
7. Defines installation of the executable and invokes Qt's deployment-script generation.

The source currently does not declare an explicit `CMAKE_CXX_STANDARD`; it relies on the Qt/CMake project setup and the compiler defaults for the language features used in this source.

---

## Dependency management

### yt-dlp search order

The application checks:

1. `~/.local/bin/yt-dlp` (or `yt-dlp.exe` on Windows).
2. The executable found on `PATH`.

The application-managed copy can be updated by the application. A package-managed copy is left to the operating system's package manager.

### FFmpeg

FFmpeg must be installed and discoverable through `PATH`. The checker looks specifically for the `ffmpeg` executable. It does not install FFmpeg automatically.

On openSUSE, install it from an enabled repository that provides the package:

```bash
sudo zypper install ffmpeg
```

### JavaScript runtime

The application recognises Deno, Node.js and Bun. If none is available, it attempts a Node.js LTS installation only for Linux x86-64 and ARM64. This is optional to the final dependency result, but some YouTube formats may not be available without a supported runtime.

### Network and permissions

Automatic setup requires outbound HTTPS access to GitHub and nodejs.org. The yt-dlp executable is written under the user's home directory, so root privileges are not required for that installation. The Node.js archive is also installed under the user's home directory.

---

## Output formats and yt-dlp arguments

The following table summarises the format logic implemented by `DownloadWorker::start()`.

| User selection | Principal yt-dlp arguments |
|---|---|
| MP3 | `-x --audio-format mp3 --audio-quality 0` |
| M4A | `-x --audio-format m4a --audio-quality 0` |
| WAV | `-x --audio-format wav` |
| Video + audio, best | `-f bestvideo+bestaudio/best --merge-output-format mp4` |
| Video + audio, capped | `-f bestvideo[height<=N]+bestaudio/best[height<=N] --merge-output-format mp4` |
| Video only, best | `-f bestvideo[ext=mp4]/bestvideo` |
| Video only, capped | `-f bestvideo[height<=N][ext=mp4]/bestvideo[height<=N]` |

The actual streams available depend on the source site, video, account access and yt-dlp extractor support. A requested maximum height does not create a higher-resolution source that does not exist.

---

## Threading and signals/slots design

Qt's signal/slot mechanism is used to separate responsibilities and communicate safely between objects.

### GUI thread

`MainWindow` and its widgets remain in the GUI thread. Widget updates are performed by main-window slots such as:

- `onDownloadLog()`
- `onDownloadProgress()`
- `onDownloadFinished()`
- `onDependencyLog()`
- `onDependencyProgress()`
- `onDependencyFinished()`

### Dependency checker

`DependencyChecker` is created with `MainWindow` as its parent and uses asynchronous `QNetworkAccessManager` operations. Its network callbacks emit status signals that the main window receives through Qt's event system.

### Download worker thread

`DownloadWorker` is created without a parent and moved to `m_downloadThread`. The `QThread::started` signal invokes its `start()` slot. The worker owns its `QProcess`, so process events and worker slots are handled in the worker's thread.

Signals emitted by the worker are delivered to `MainWindow` in the GUI thread through Qt's automatic cross-thread connection behaviour. The cancellation signal travels in the opposite direction to the worker's thread.

The worker is connected to `QThread::finished` using `QObject::deleteLater`, so its deletion is deferred until the thread is finishing. The main window waits for the thread before clearing its worker pointer.

---

## Troubleshooting

### CMake cannot find Qt 6

Check that Qt 6 development packages are installed and that the installed version is at least 6.5:

```bash
pkg-config --modversion Qt6Core
cmake -S . -B build
```

If multiple Qt installations exist, configure `CMAKE_PREFIX_PATH` to point to the intended Qt installation.

### Resource compiler reports missing files

Check that the file paths in `resources.qrc` exist relative to the `.qrc` file. In the supplied archive, the `.qrc` expects a `resources/` directory that is not present. Correct the file placement or the `.qrc` paths before building.

### Start remains disabled

Read the dependency log. The most common cause is that `ffmpeg` cannot be found on `PATH`.

```bash
command -v ffmpeg
command -v yt-dlp
```

If FFmpeg is missing, install it and restart the application.

### yt-dlp is found but YouTube formats are missing

Check whether a JavaScript runtime is available:

```bash
command -v deno
command -v node
command -v bun
```

The application logs a warning if none is found. Install one of the supported runtimes and restart the application.

### yt-dlp update does not run

If yt-dlp was installed by the operating system package manager, the application deliberately does not self-update it. Update it using the relevant package manager, for example:

```bash
sudo zypper update yt-dlp
```

The application-managed standalone copy is the one under `~/.local/bin/yt-dlp`.

### Download fails to start

Check that the selected yt-dlp executable exists and is executable:

```bash
ls -l ~/.local/bin/yt-dlp
command -v yt-dlp
```

Also check the application log for the last `ERROR:` line and the reported process exit code.

### Browser authentication fails

- Confirm that the selected browser profile is the one currently logged in.
- Close the browser if its cookie database is locked, then retry.
- For Firefox, confirm that the profile contains `cookies.sqlite`.
- Try the Custom browser/profile option with the exact profile path.
- Alternatively, export a fresh `cookies.txt` file from a trusted local process and select it in the Cookies menu.

Cookie files grant access to authenticated sessions. Keep them private and remove them when no longer required.

### Playlist progress looks unusual

The worker estimates overall playlist progress using the current item number, total item count and current file percentage. yt-dlp output formats can change over time; if the progress parser no longer recognises a line, the log may still show the raw message but the progress bar may not advance as expected.

### Node.js auto-install fails

The automatic Node.js installer is limited to Linux x86-64 and ARM64 in this source. It also requires network access, `tar` and `xz`. Install Node.js manually if the automatic path cannot complete:

```bash
sudo zypper install nodejs-default
```

---

## Security, privacy and responsible use

- Only download material that you own, are licensed to download, or have explicit permission to save. Follow the terms and rules that apply to the source website and your jurisdiction.
- Browser cookies and `cookies.txt` files are authentication credentials. Treat them like passwords; do not send them to anyone, commit them to a repository or leave them in a shared download folder.
- The application passes URLs and cookie selections to the external yt-dlp process. Do not use it with untrusted scripts or binaries substituted for yt-dlp.
- The dependency checker downloads executable code from the official yt-dlp GitHub release endpoint and Node.js distribution endpoint. The Node.js archive is checked against the published SHA-256 list before extraction. The yt-dlp binary download in this source is not independently checksum-verified.
- The program's network requests use HTTPS. Network access is needed for automatic installation and for yt-dlp to retrieve remote media.
- The application does not bypass DRM. It explicitly recognises yt-dlp's “This video is DRM protected” message and reports that the content cannot be downloaded.

---

## Project structure

The source portion of the project is organised as follows (generated build files and the duplicate patch snapshot are omitted):

```text
UtubeDownLoader/
├── CMakeLists.txt
├── main.cpp
├── mainwindow.ui
├── mainwindow.h
├── mainwindow.cpp
├── DependencyChecker.h
├── DependencyChecker.cpp
├── DownloadWorker.h
├── DownloadWorker.cpp
├── InfoDialogs.h
├── InfoDialogs.cpp
├── resources.qrc
├── aboutme.html
├── me_circle.png
├── filestructure.log
├── Notes/
│   └── yt_dip_Commands.txt
└── Patches/
    └── utube_patched_sources/
        ├── DependencyChecker.cpp
        ├── DependencyChecker.h
        ├── DownloadWorker.cpp
        ├── DownloadWorker.h
        ├── mainwindow.cpp
        ├── mainwindow.h
        ├── InfoDialogs.cpp
        └── InfoDialogs.h
```

The `build/` directory contains generated CMake, Qt MOC/UI output, object files and the compiled executable. It should be treated as disposable build output rather than source code.

---

## Maintenance notes

- Keep the `DownloadFormat` enum and the menu actions in `MainWindow::createDownloadMenu()` consistent when adding a new output type.
- Keep the yt-dlp argument construction in `DownloadWorker::start()` as the authoritative place for format behaviour.
- If yt-dlp changes its progress output, update the regular expressions `kPercentRe` and `kItemRe` and test both single downloads and playlists.
- If a new browser is added, update the Cookies menu and verify the browser identifier accepted by yt-dlp.
- If a new platform is added, review `platformAssetName()`, Node.js architecture detection, archive extraction and deployment configuration.
- Keep the resource aliases stable or update every C++ reference that uses them.
- Rebuild from a clean build directory after changing CMake, Qt resources or generated UI definitions.

---

*README prepared from the supplied project source archive. Where behaviour depends on external yt-dlp extractors, FFmpeg, browser profiles or remote site policies, the actual result may vary with those external components and their versions.*
