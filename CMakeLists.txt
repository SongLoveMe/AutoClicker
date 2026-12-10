cmake_minimum_required(VERSION 3.16)
project(AutoClicker VERSION 2.4.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Find Qt6
find_package(Qt6 REQUIRED COMPONENTS Widgets Core Gui)

# Source files
set(SOURCES
    assets/resources.qrc
    src/main.cpp
    src/MainWindow.cpp
    src/core/WindowsPlatformAdapter.cpp
    src/core/ClickEngine.cpp
    src/utils/ConfigManager.cpp
)

set(HEADERS
    src/AppTheme.h
    src/MainWindow.h
    src/core/PlatformAdapter.h
    src/core/WindowsPlatformAdapter.h
    src/core/ClickEngine.h
    src/utils/ConfigManager.h
)

# Create a GUI executable on Windows so launching the .exe does not open a console.
if(WIN32)
    enable_language(RC)
    configure_file(assets/AutoClicker.rc.in "${CMAKE_CURRENT_BINARY_DIR}/AutoClicker.rc" @ONLY)
    add_executable(AutoClicker WIN32 ${SOURCES} ${HEADERS} "${CMAKE_CURRENT_BINARY_DIR}/AutoClicker.rc")
else()
    add_executable(AutoClicker ${SOURCES} ${HEADERS})
endif()

# Link Qt libraries
target_link_libraries(AutoClicker PRIVATE
    Qt6::Widgets
    Qt6::Core
    Qt6::Gui
)

# The CMake project version is the canonical version for the executable and installer.
target_compile_definitions(AutoClicker PRIVATE
    AUTOCLICKER_VERSION="${PROJECT_VERSION}"
)

# Windows specific libraries
if(WIN32)
    target_link_libraries(AutoClicker PRIVATE
        user32
    )
    target_compile_definitions(AutoClicker PRIVATE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
        WINVER=0x0A00
        _WIN32_WINNT=0x0A00
    )
endif()

# Include directories
target_include_directories(AutoClicker PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core
)

# Output directory
set_target_properties(AutoClicker PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)

# Install rules
install(TARGETS AutoClicker RUNTIME DESTINATION .)
