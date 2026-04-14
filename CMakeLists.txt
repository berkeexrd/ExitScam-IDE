cmake_minimum_required(VERSION 3.20)

project(ModernAI-IDE VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_TOOLCHAIN_FILE)
    message(WARNING "CMAKE_TOOLCHAIN_FILE not set. Use: -DCMAKE_TOOLCHAIN_FILE=libs/vcpkg/scripts/buildsystems/vcpkg.cmake")
endif()

find_package(glfw3   CONFIG REQUIRED)
find_package(imgui   CONFIG REQUIRED)
find_package(GLEW             REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(CURL    CONFIG REQUIRED)

set(TEXT_EDIT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/libs/ImGuiColorTextEdit")
include_directories(${TEXT_EDIT_DIR})

set(IDE_SOURCES

    src/main.cpp
    src/theme.cpp
    src/utils.cpp
    src/terminal_manager.cpp
    src/ai_engine.cpp

    src/ui/title_bar.cpp
    src/ui/activity_bar.cpp
    src/ui/explorer.cpp
    src/ui/search.cpp
    src/ui/source_control.cpp
    src/ui/tab_editor.cpp
    src/ui/console.cpp
    src/ui/ai_panel.cpp
    src/ui/welcome_screen.cpp
    src/ui/status_bar.cpp
    src/ui/settings_panel.cpp

    ${TEXT_EDIT_DIR}/TextEditor.cpp
)

add_executable(${PROJECT_NAME} ${IDE_SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE
    src
    src/ui
    ${TEXT_EDIT_DIR}
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    glfw
    imgui::imgui
    GLEW::GLEW
    nlohmann_json::nlohmann_json
    CURL::libcurl
    opengl32
    ole32
    uuid
)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/resources"
    "$<TARGET_FILE_DIR:${PROJECT_NAME}>/resources"
    COMMENT "Copying resources..."
)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)
source_group("Source"          FILES src/main.cpp src/theme.cpp src/utils.cpp src/terminal_manager.cpp)
source_group("Source/Headers"  FILES src/ide.h src/design.h src/theme.h src/utils.h src/terminal_manager.h)
source_group("Source/UI"       FILES
    src/ui/title_bar.cpp   src/ui/title_bar.h
    src/ui/activity_bar.cpp src/ui/activity_bar.h
    src/ui/explorer.cpp    src/ui/explorer.h
    src/ui/tab_editor.cpp  src/ui/tab_editor.h
    src/ui/console.cpp     src/ui/console.h
    src/ui/ai_panel.cpp    src/ui/ai_panel.h
    src/ui/source_control.cpp src/ui/source_control.h
    src/ui/status_bar.cpp  src/ui/status_bar.h
    src/ui/settings_panel.cpp src/ui/settings_panel.h
)
source_group("External/TextEdit" FILES ${TEXT_EDIT_DIR}/TextEditor.cpp ${TEXT_EDIT_DIR}/TextEditor.h)