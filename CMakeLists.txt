cmake_minimum_required(VERSION 3.16)
project(os-desktop VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required Qt components (Qt 6.10.1)
# find_package(Qt6 6.10.1 REQUIRED COMPONENTS Core Quick QuickControls2)
find_package(Qt6 REQUIRED COMPONENTS Core Quick QuickControls2 WebEngineWidgets WebEngineQuick Gui WebEngineCore )

# Enable automatic MOC, UIC, and RCC
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Source files
set(SOURCES
    src/main.cpp
    src/AppManager.cpp
    src/SystemManager.cpp
    src/SystemUtils.cpp
    src/WindowManager.cpp
    src/NotificationManager.cpp
    src/AppConfig.cpp
    src/JobScheduler.cpp
    src/JobWorker.cpp
    qml.qrc
)

set(QML_FILES
    qml/main.qml
    qml/LoginPage.qml
    qml/HomePage.qml
    qml/GlobalLoading.qml
    qml/TopBar.qml
    qml/Dock.qml
    qml/AppWindow.qml
    qml/NotificationItem.qml
    qml/NotificationManager.qml
    qml/DigitalHumanWindow.qml
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Link Qt libraries
target_link_libraries(${PROJECT_NAME}
    Qt6::Core
    Qt6::Quick
    Qt6::QuickControls2  # Ensure QuickControls2 is linked
    Qt6::WebEngineWidgets  # For WebEngine Widgets support
    Qt6::WebEngineQuick   # For WebEngine QML support
    Qt6::WebEngineCore
    Qt6::Gui
)

# Link X11 library on Linux for window embedding
if(UNIX AND NOT APPLE)
    find_package(X11 REQUIRED)
    target_link_libraries(${PROJECT_NAME} ${X11_LIBRARIES})
    target_include_directories(${PROJECT_NAME} PRIVATE ${X11_INCLUDE_DIR})
endif()

# Set QML import path
set_target_properties(${PROJECT_NAME} PROPERTIES
    WIN32_EXECUTABLE FALSE
    MACOSX_BUNDLE FALSE
)

# Install target
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
)

# Install QML files
install(FILES ${QML_FILES}
    DESTINATION share/${PROJECT_NAME}/qml
)

# Install desktop file
install(FILES ${PROJECT_NAME}.desktop
    DESTINATION share/applications
)

# Install autostart desktop file
install(FILES ${PROJECT_NAME}-autostart.desktop
    DESTINATION ${CMAKE_INSTALL_PREFIX}/.config/autostart
    RENAME ${PROJECT_NAME}.desktop
)
