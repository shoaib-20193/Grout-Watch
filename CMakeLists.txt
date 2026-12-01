cmake_minimum_required(VERSION 3.16)
project(GroutWatch LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Reproducible SQLite3 discovery:
# 1. User-supplied SQLITE3_ROOT (if set)
# 2. Compiler toolchain ../opt (standard for WinLibs/MinGW-w64 distributions)
# 3. Standard CMake FindSQLite3 paths
set(SQLITE3_ROOT "" CACHE PATH "Optional root directory containing SQLite3 include/ and lib/")

get_filename_component(_CXX_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
get_filename_component(_TOOLCHAIN_OPT_DIR "${_CXX_BIN_DIR}/../opt" ABSOLUTE)

set(_SQLITE_HINT_INCLUDE "")
set(_SQLITE_HINT_LIB "")
if(SQLITE3_ROOT)
    list(APPEND _SQLITE_HINT_INCLUDE "${SQLITE3_ROOT}/include" "${SQLITE3_ROOT}")
    list(APPEND _SQLITE_HINT_LIB "${SQLITE3_ROOT}/lib" "${SQLITE3_ROOT}")
endif()
if(EXISTS "${_TOOLCHAIN_OPT_DIR}/include/sqlite3.h")
    list(APPEND _SQLITE_HINT_INCLUDE "${_TOOLCHAIN_OPT_DIR}/include")
    list(APPEND _SQLITE_HINT_LIB "${_TOOLCHAIN_OPT_DIR}/lib")
endif()

find_path(SQLITE3_INCLUDE_DIR
    NAMES sqlite3.h
    HINTS ${_SQLITE_HINT_INCLUDE}
)
find_library(SQLITE3_LIBRARY
    NAMES sqlite3 libsqlite3
    HINTS ${_SQLITE_HINT_LIB}
)

if(NOT SQLITE3_INCLUDE_DIR OR NOT SQLITE3_LIBRARY)
    find_package(SQLite3 REQUIRED)
    set(GROUTWATCH_SQLITE_TARGET SQLite::SQLite3)
else()
    add_library(SQLite3_Resolved UNKNOWN IMPORTED)
    set_target_properties(SQLite3_Resolved PROPERTIES
        IMPORTED_LOCATION "${SQLITE3_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${SQLITE3_INCLUDE_DIR}"
    )
    set(GROUTWATCH_SQLITE_TARGET SQLite3_Resolved)
    message(STATUS "Found SQLite3 header: ${SQLITE3_INCLUDE_DIR}")
    message(STATUS "Found SQLite3 library: ${SQLITE3_LIBRARY}")
endif()

function(groutwatch_apply_warnings target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /D_CRT_SECURE_NO_WARNINGS)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

# Enable CTest
enable_testing()

# Standalone Custom Data Structures Library (zero SQLite / HTTP / STL container dependencies)
add_library(groutwatch_ds STATIC
    src/ds/Graph.cpp
)
target_include_directories(groutwatch_ds PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
groutwatch_apply_warnings(groutwatch_ds)

# Standalone Data Structures Unit Tests
add_executable(test_ds
    tests/test_ds.cpp
)
target_link_libraries(test_ds PRIVATE groutwatch_ds)
groutwatch_apply_warnings(test_ds)
add_test(NAME DataStructuresUnitTests COMMAND test_ds)

# GroutWatch Core Library (JSON, SQLite repos, Services, HTTP server)
add_library(groutwatch_core STATIC
    src/util/Json.cpp
    src/db/Database.cpp
    src/db/CatalogRepo.cpp
    src/db/UserRepo.cpp
    src/service/CatalogIndex.cpp
    src/service/UserStateManager.cpp
    src/http/HttpServer.cpp
    src/http/ApiRoutes.cpp
)
target_include_directories(groutwatch_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(groutwatch_core PUBLIC groutwatch_ds ${GROUTWATCH_SQLITE_TARGET})
if(WIN32)
    target_link_libraries(groutwatch_core PUBLIC ws2_32)
endif()
groutwatch_apply_warnings(groutwatch_core)

# GroutWatch HTTP Server Executable
add_executable(groutwatch_server
    src/main.cpp
)
target_link_libraries(groutwatch_server PRIVATE groutwatch_core)
groutwatch_apply_warnings(groutwatch_server)

# GroutWatch Integration & Domain Tests (uses isolated test DB)
add_executable(test_app
    tests/test_app.cpp
)
target_link_libraries(test_app PRIVATE groutwatch_core)
groutwatch_apply_warnings(test_app)
add_test(NAME AppIntegrationTests
    COMMAND test_app
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)
