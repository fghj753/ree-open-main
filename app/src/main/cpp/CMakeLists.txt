cmake_minimum_required(VERSION 3.22.1)

project("holisory")
set(CMAKE_C_VISIBILITY_PRESET hidden)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

set(IMGUI_SOURCES
        wLibs/ImGui/imgui.cpp
        wLibs/ImGui/imgui_draw.cpp
        wLibs/ImGui/imgui_tables.cpp
        wLibs/ImGui/imgui_widgets.cpp
        wLibs/ImGui/backends/imgui_impl_opengl3.cpp
)

set(COMMON_SOURCES
        func/bools.cpp
        wLibs/iconvlite.cpp
)

# Main cheat library (injected into game process)
add_library(holisory SHARED
        main.cpp
        ${COMMON_SOURCES}
        ${IMGUI_SOURCES}
)

find_library(EGL_LIBRARY EGL)
find_library(GLES3_LIBRARY GLESv3)

target_link_libraries(holisory
        ${EGL_LIBRARY}
        ${GLES3_LIBRARY}
        android
        log
        GLESv3
        dobby
        z
        curl
)

# Injector library (runs in our app process, uses ptrace)
add_library(injector SHARED
        injector.cpp
)

target_link_libraries(injector
        android
        log
        dl
)

set(DOBBY_LIB_PATH "${CMAKE_CURRENT_SOURCE_DIR}/wLibs/libdobby.a")
if(EXISTS ${DOBBY_LIB_PATH})
    add_library(dobby STATIC IMPORTED)
    set_target_properties(dobby PROPERTIES
            IMPORTED_LOCATION "${DOBBY_LIB_PATH}"
    )
else()
    message(WARNING "Dobby library not found: ${DOBBY_LIB_PATH}")
endif()

set(CURL_LIB_PATH "${CMAKE_CURRENT_SOURCE_DIR}/wLibs/curl/libcurl.a")
if(EXISTS ${CURL_LIB_PATH})
    add_library(curl STATIC IMPORTED)
    set_target_properties(curl PROPERTIES
            IMPORTED_LOCATION "${CURL_LIB_PATH}"
    )
else()
    message(WARNING "cURL library not found: ${CURL_LIB_PATH}")
endif()

target_include_directories(holisory PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/wLibs/memory/Dobby"
        "${CMAKE_CURRENT_SOURCE_DIR}/wLibs/curl"
)

target_include_directories(injector PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/wLibs/memory/Dobby"
)