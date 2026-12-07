cmake_minimum_required(VERSION 3.16)
project(PhotoEditorPro VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(photo_editor_pro
    src/main.cpp
)

target_include_directories(photo_editor_pro PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
