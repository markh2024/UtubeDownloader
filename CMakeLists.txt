cmake_minimum_required(VERSION 3.19)
project(UTube_DownLoader LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)
find_package(Qt6 REQUIRED COMPONENTS Network)

qt_standard_project_setup()

qt_add_executable(UTube_DownLoader
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    DependencyChecker.h
    DependencyChecker.cpp
    DownloadWorker.h
    DownloadWorker.cpp
    InfoDialogs.h
    InfoDialogs.cpp
    resources.qrc
)

target_link_libraries(UTube_DownLoader
    PRIVATE
        Qt::Core
        Qt::Widgets
)
target_link_libraries(UTube_DownLoader PRIVATE Qt6::Network)

install(TARGETS UTube_DownLoader
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET UTube_DownLoader
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
