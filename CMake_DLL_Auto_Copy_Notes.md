# CMake 自动复制 DLL 到 exe 目录笔记

这份笔记记录 Qt/CMake 项目里常用的一句配置：

```cmake
add_custom_command(TARGET 你的目标名 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "DLL 文件路径"
        "$<TARGET_FILE_DIR:你的目标名>"
    COMMENT "Copying runtime dll"
)
```

## 1. 这句话解决什么问题

Windows 程序运行时，如果 exe 依赖某个 dll，系统通常需要在 exe 同目录、系统目录或 PATH 环境变量里找到这个 dll。

开发 Qt/CMake 项目时，第三方库的 dll 往往在库目录里，例如：

```text
D:/Lib/DLL/libqrencode/bin/qrencode.dll
```

但是你的程序 exe 可能在：

```text
build/Desktop_Qt_6_2_4_MSVC2019_64bit-Release/QR.exe
```

如果 exe 旁边没有 `qrencode.dll`，程序启动时可能会报错：

```text
无法继续执行代码，因为找不到 qrencode.dll
```

所以我们让 CMake 在每次构建完成后，自动把 dll 复制到 exe 所在目录。

## 2. 最简单模板

假设你的程序目标叫 `MyApp`，要复制的 dll 是：

```text
D:/Lib/some_library/bin/some.dll
```

CMake 可以这样写：

```cmake
set(MY_DLL_PATH "D:/Lib/some_library/bin/some.dll")

add_custom_command(TARGET MyApp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${MY_DLL_PATH}"
        "$<TARGET_FILE_DIR:MyApp>"
    COMMENT "Copying runtime dll"
)
```

## 3. 每一行是什么意思

```cmake
add_custom_command(...)
```

给 CMake 添加一个自定义命令。

```cmake
TARGET MyApp
```

表示这个命令绑定到 `MyApp` 这个目标上。

`MyApp` 必须是你前面用 `add_executable` 或 `qt_add_executable` 创建的目标名。

```cmake
POST_BUILD
```

表示在 `MyApp.exe` 构建完成之后执行。

```cmake
COMMAND ${CMAKE_COMMAND} -E copy_if_different
```

调用 CMake 自带的文件复制命令。

`copy_if_different` 的意思是：只有源文件和目标文件不一样时才复制，避免每次都重复覆盖。

```cmake
"${MY_DLL_PATH}"
```

这是源 dll 的路径。

```cmake
"$<TARGET_FILE_DIR:MyApp>"
```

这是目标目录，也就是 `MyApp.exe` 所在目录。

## 4. Debug 和 Release 的 DLL 不一样怎么办

很多 MSVC 库会把 Debug 版 dll 命名为带 `d` 的版本，例如：

```text
Release: qrencode.dll
Debug:   qrencoded.dll
```

这种情况可以写：

```cmake
set(MY_DLL_DEBUG "D:/Lib/some_library/debug/bin/somed.dll")
set(MY_DLL_RELEASE "D:/Lib/some_library/bin/some.dll")

add_custom_command(TARGET MyApp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<IF:$<CONFIG:Debug>,${MY_DLL_DEBUG},${MY_DLL_RELEASE}>"
        "$<TARGET_FILE_DIR:MyApp>"
    COMMENT "Copying runtime dll"
)
```

关键是这一句：

```cmake
"$<IF:$<CONFIG:Debug>,${MY_DLL_DEBUG},${MY_DLL_RELEASE}>"
```

它的意思是：

```text
如果当前构建配置是 Debug，就复制 MY_DLL_DEBUG。
否则复制 MY_DLL_RELEASE。
```

## 5. 当前 QR 项目的实际写法

你的项目目标名是：

```text
QR
```

你的 libqrencode 路径是：

```text
D:/Lib/DLL/libqrencode
```

所以当前项目里使用的是：

```cmake
set(QRENCODE_DLL_RELEASE "${QRENCODE_ROOT}/bin/qrencode.dll")
set(QRENCODE_DLL_DEBUG "${QRENCODE_ROOT}/debug/bin/qrencoded.dll")

add_custom_command(TARGET QR POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<IF:$<CONFIG:Debug>,${QRENCODE_DLL_DEBUG},${QRENCODE_DLL_RELEASE}>"
        "$<TARGET_FILE_DIR:QR>"
    COMMENT "Copying libqrencode runtime dll"
)
```

## 6. 使用时要记住的三个点

第一，`TARGET` 后面写的是你的 CMake 目标名，不一定等于项目名。

例如：

```cmake
qt_add_executable(QR ...)
```

这里目标名就是 `QR`。

第二，`$<TARGET_FILE_DIR:目标名>` 表示 exe 所在目录。

例如：

```cmake
"$<TARGET_FILE_DIR:QR>"
```

表示 `QR.exe` 所在目录。

第三，复制 dll 只解决运行时找 dll 的问题。

编译时仍然需要：

```cmake
target_include_directories(...)
target_link_libraries(...)
```

也就是说：

```text
include 负责找到 .h
lib     负责链接 .lib
dll     负责程序运行
```

## 7. 常见错误

错误一：只复制了 dll，但没有链接 lib。

结果：编译或链接失败。

错误二：链接了 lib，但没有复制 dll。

结果：编译成功，但运行时报找不到 dll。

错误三：Debug 程序链接了 Release 库，或者 Release 程序链接了 Debug 库。

结果：可能链接失败，也可能运行不稳定。

## 8. 推荐记忆模板

普通 DLL：

```cmake
set(MY_DLL "D:/xxx/bin/xxx.dll")

add_custom_command(TARGET MyApp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${MY_DLL}"
        "$<TARGET_FILE_DIR:MyApp>"
)
```

区分 Debug 和 Release：

```cmake
set(MY_DLL_DEBUG "D:/xxx/debug/bin/xxxd.dll")
set(MY_DLL_RELEASE "D:/xxx/bin/xxx.dll")

add_custom_command(TARGET MyApp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<IF:$<CONFIG:Debug>,${MY_DLL_DEBUG},${MY_DLL_RELEASE}>"
        "$<TARGET_FILE_DIR:MyApp>"
)
```

