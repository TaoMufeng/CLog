cmake_minimum_required(VERSION 4.0)
project(CLog C)

set(CMAKE_C_STANDARD 23)

add_library(Log
        src/Logger.c
        src/LogConfig.c
        src/LogCache.c
        src/LogWriter.c
        src/LogConsoleWriter.c
        src/LogFileWriter.c
        src/LogFactory.c
        src/LogEnum.c
        src/LogUtil.c
        src/Debug.c
)
add_executable(CLog main.c)
target_link_libraries(CLog Log)
