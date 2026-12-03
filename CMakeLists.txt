cmake_minimum_required(VERSION 3.15)
project(FaceAttendanceQt LANGUAGES CXX C RC)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORC OFF)

# 动态 CRT，与 Qt 5.15.2 msvc2019_64 / facedetect 库保持一致
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

add_definitions(-DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0601
                -D_CRT_SECURE_NO_WARNINGS -DNOMINMAX)

if(MSVC)
    add_compile_options(/utf-8 /MP)
endif()

# Qt 5.15.2（截图中的 VS 配置）：可用 CMAKE_PREFIX_PATH 或 QT_ROOT_DIR 覆盖
if(NOT DEFINED CMAKE_PREFIX_PATH)
    set(CMAKE_PREFIX_PATH "E:/Qt/5.15.2/msvc2019_64")
endif()
find_package(Qt5 5.15 REQUIRED COMPONENTS Core Gui Widgets)

set(ROOT "${CMAKE_CURRENT_SOURCE_DIR}")
set(THIRDPARTY "${ROOT}/3dparty")
set(OUT_DIR "${ROOT}/bin")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${OUT_DIR}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${OUT_DIR}")
foreach(cfg Debug Release RelWithDebInfo MinSizeRel)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${cfg} "${OUT_DIR}")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${cfg} "${OUT_DIR}")
endforeach()

# sqlite3
add_library(sqlite3 STATIC "${THIRDPARTY}/sqlite/sqlite3.c")
set_target_properties(sqlite3 PROPERTIES LINKER_LANGUAGE C)
target_include_directories(sqlite3 PUBLIC "${THIRDPARTY}/sqlite")

file(GLOB_RECURSE UI_SOURCES "${ROOT}/src/ui/*.cpp")
file(GLOB_RECURSE UI_HEADERS "${ROOT}/src/ui/*.h")

add_executable(FaceAttendanceQt WIN32
    app.rc
    src/main.cpp
    src/core/Common.cpp
    src/core/AppManager.cpp
    src/db/Database.cpp
    src/face/FaceEngine.cpp
    src/face/CameraCapture.cpp
    ${UI_SOURCES}
    ${UI_HEADERS}
)

target_include_directories(FaceAttendanceQt PRIVATE
    "${ROOT}/src"
    "${ROOT}/src/core"
    "${ROOT}/src/db"
    "${ROOT}/src/face"
    "${ROOT}/src/ui"
    "${ROOT}/src/ui/dialogs"
    "${THIRDPARTY}/sqlite"
    "${THIRDPARTY}/face_sdk/include"
)

target_link_libraries(FaceAttendanceQt PRIVATE
    Qt5::Core Qt5::Gui Qt5::Widgets Qt5::WinMain
    sqlite3
    "${THIRDPARTY}/face_sdk/lib/facedetect.lib"
    comctl32 gdi32 gdiplus user32 ole32 oleaut32 uuid shell32 strmiids
)

# 运行时资源部署
set(DEPLOY_DIR "$<TARGET_FILE_DIR:FaceAttendanceQt>")
add_custom_command(TARGET FaceAttendanceQt POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${ROOT}/skin" "${DEPLOY_DIR}/skin"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${ROOT}/app.ico" "${DEPLOY_DIR}/app.ico"
    COMMENT "Deploying skin resources and icon"
)
file(GLOB FACE_DLLS "${THIRDPARTY}/face_sdk/bin/*.dll")
foreach(dll ${FACE_DLLS})
    add_custom_command(TARGET FaceAttendanceQt POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${dll}" "${DEPLOY_DIR}/"
    )
endforeach()
file(GLOB FACE_MODELS "${THIRDPARTY}/face_sdk/models/*.gguf")
foreach(m ${FACE_MODELS})
    add_custom_command(TARGET FaceAttendanceQt POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${DEPLOY_DIR}/models"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${m}" "${DEPLOY_DIR}/models/"
    )
endforeach()
