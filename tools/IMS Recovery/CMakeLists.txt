cmake_minimum_required(VERSION 3.16)
project(IMSRecovery VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTORCC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Sql Network)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Sql Network)

add_executable(IMSRecovery WIN32
    src/main.cpp
    src/recoverydb.cpp
    src/mainwindow.cpp
    src/checkin.cpp
    src/sysinfo.cpp
    src/osauth.cpp
    resources/resources.qrc
)
# Camera check-in needs Qt 6 Multimedia. Without it the tool still builds and records no photo.
if(QT_VERSION_MAJOR EQUAL 6)
    find_package(Qt6 QUIET COMPONENTS Multimedia MultimediaWidgets)
    if(Qt6MultimediaWidgets_FOUND)
        target_link_libraries(IMSRecovery PRIVATE Qt6::Multimedia Qt6::MultimediaWidgets)
        target_compile_definitions(IMSRecovery PRIVATE IMS_CAMERA)
    else()
        message(WARNING "Qt Multimedia not found: building without camera check-in")
    endif()
endif()
if(WIN32)
    target_sources(IMSRecovery PRIVATE resources/app.rc)
endif()
target_link_libraries(IMSRecovery PRIVATE Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Sql Qt${QT_VERSION_MAJOR}::Network)
if(WIN32)
    target_link_libraries(IMSRecovery PRIVATE advapi32 credui ole32 shell32)
endif()
