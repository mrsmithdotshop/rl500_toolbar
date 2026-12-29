cmake_minimum_required(VERSION 3.16)
project(RL500Toolbar VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Core Gui Network)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

include_directories(include)

# App icon: copied into RL500Toolbar.app/Contents/Resources
set(APP_ICON "${CMAKE_SOURCE_DIR}/resources/camera.icns")
set_source_files_properties(${APP_ICON} PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")

qt_add_executable(rl500_toolbar MACOSX_BUNDLE
    main.cpp
    src/ToolbarWindow.cpp
    src/ViscaClient.cpp
    src/SettingsDialog.cpp
    include/ToolbarWindow.hpp
    include/ViscaClient.hpp
    include/SettingsDialog.hpp
    ${APP_ICON}
)

# The app bundle is named RL500Toolbar.app; Info.plist comes from the template
# so we can include NSLocalNetworkUsageDescription (required on macOS 15+
# for sending UDP to devices on the local network).
set_target_properties(rl500_toolbar PROPERTIES
    OUTPUT_NAME "RL500Toolbar"
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_SOURCE_DIR}/resources/Info.plist.in"
    MACOSX_BUNDLE_GUI_IDENTIFIER "org.local.rl500toolbar"
    MACOSX_BUNDLE_BUNDLE_NAME "RL500Toolbar"
    MACOSX_BUNDLE_ICON_FILE "camera.icns"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
)

target_link_libraries(rl500_toolbar PRIVATE Qt6::Widgets Qt6::Core Qt6::Gui Qt6::Network)
