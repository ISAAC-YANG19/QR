cmake_minimum_required(VERSION 3.16)

project(QR VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

set(PROJECT_SOURCES
        main.cpp
        QRTool.cpp
        QRTool.h
        QrGenerator.cpp
        QrGenerator.h
        QRTool.ui
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(QR
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
    )
# Define target properties for Android with Qt 6 as:
#    set_property(TARGET QR APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
#                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
# For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation
else()
    if(ANDROID)
        add_library(QR SHARED
            ${PROJECT_SOURCES}
        )
# Define properties for Android with Qt 5 after find_package() calls as:
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    else()
        add_executable(QR
            ${PROJECT_SOURCES}
        )
    endif()
endif()

target_link_libraries(QR PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

# 统一设置程序输出目录。
# CMAKE_CURRENT_SOURCE_DIR 是当前 CMakeLists.txt 所在目录，也就是：
#   D:/YangQiuJun/CreaterQR/QR
# 所以 ../Bin 就是：
#   D:/YangQiuJun/CreaterQR/Bin
#
# 这样构建完成后的 QR.exe 会放到 Bin 目录里。
# 后面复制 libqrencode.dll 时使用的是 "$<TARGET_FILE_DIR:QR>"，
# 所以 dll 也会自动复制到同一个 Bin 目录。
set(APP_BIN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../Bin")

# 确保 Bin 目录存在；如果不存在，CMake 配置时会自动创建。
file(MAKE_DIRECTORY "${APP_BIN_DIR}")

# libqrencode 是一个常用的 C 语言二维码编码库。
# 你的库放在 D:/Lib/DLL/libqrencode，所以这里给一个默认路径。
# 如果以后你把库移动到了别的位置，只需要在 Qt Creator 的 CMake 配置里改：
#   QRENCODE_ROOT=新的路径
set(QRENCODE_ROOT "D:/Lib/DLL/libqrencode" CACHE PATH "libqrencode install directory")

# 头文件路径：需要找到 qrencode.h。
find_path(QRENCODE_INCLUDE_DIR
    NAMES qrencode.h
    PATHS "${QRENCODE_ROOT}/include"
    NO_DEFAULT_PATH
)

# Release 链接库：发布版一般叫 qrencode.lib。
find_library(QRENCODE_LIBRARY_RELEASE
    NAMES qrencode
    PATHS "${QRENCODE_ROOT}/lib"
    NO_DEFAULT_PATH
)

# Debug 链接库：vcpkg/MSVC 风格通常会在名字后面加 d，也就是 qrencoded.lib。
find_library(QRENCODE_LIBRARY_DEBUG
    NAMES qrencoded qrencode
    PATHS "${QRENCODE_ROOT}/debug/lib"
    NO_DEFAULT_PATH
)

# DLL 路径：运行程序时 exe 旁边必须能找到对应的 dll。
set(QRENCODE_DLL_RELEASE "${QRENCODE_ROOT}/bin/qrencode.dll")
set(QRENCODE_DLL_DEBUG "${QRENCODE_ROOT}/debug/bin/qrencoded.dll")

if(QRENCODE_INCLUDE_DIR AND QRENCODE_LIBRARY_RELEASE)
    target_include_directories(QR PRIVATE ${QRENCODE_INCLUDE_DIR})

    # MSVC 下 Debug 和 Release 最好分别链接对应版本的 .lib。
    # 如果没有 Debug 库，就退回使用 Release 库。
    if(QRENCODE_LIBRARY_DEBUG)
        target_link_libraries(QR PRIVATE
            optimized ${QRENCODE_LIBRARY_RELEASE}
            debug ${QRENCODE_LIBRARY_DEBUG}
        )
    else()
        target_link_libraries(QR PRIVATE ${QRENCODE_LIBRARY_RELEASE})
    endif()

    # 构建完成后，把运行所需的 DLL 自动复制到 exe 所在目录。
    # 这样你按 Qt Creator 的“运行”按钮时，不需要手动复制 dll。
    add_custom_command(TARGET QR POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<IF:$<CONFIG:Debug>,${QRENCODE_DLL_DEBUG},${QRENCODE_DLL_RELEASE}>"
            "$<TARGET_FILE_DIR:QR>"
        COMMENT "Copying libqrencode runtime dll"
    )

    message(STATUS "libqrencode found: real QR code generation is enabled.")
    message(STATUS "libqrencode include: ${QRENCODE_INCLUDE_DIR}")
    message(STATUS "libqrencode release lib: ${QRENCODE_LIBRARY_RELEASE}")
    message(STATUS "libqrencode debug lib: ${QRENCODE_LIBRARY_DEBUG}")
else()
    message(FATAL_ERROR "libqrencode not found. Please check QRENCODE_ROOT: ${QRENCODE_ROOT}")
endif()

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.QR)
endif()
set_target_properties(QR PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
    RUNTIME_OUTPUT_DIRECTORY "${APP_BIN_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${APP_BIN_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${APP_BIN_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${APP_BIN_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${APP_BIN_DIR}"
)

include(GNUInstallDirs)
install(TARGETS QR
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(QR)
endif()
