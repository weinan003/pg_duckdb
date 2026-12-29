cmake_minimum_required(VERSION 3.19)
project(pg_duckdb LANGUAGES C CXX)

if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "pg_duckdb requires an x64 MSVC toolchain")
endif()

foreach(dir includedir includedir-server libdir)
    execute_process(COMMAND "${PG_CONFIG}" "--${dir}"
                    OUTPUT_VARIABLE pg_${dir} OUTPUT_STRIP_TRAILING_WHITESPACE
                    COMMAND_ERROR_IS_FATAL ANY)
    file(TO_CMAKE_PATH "${pg_${dir}}" pg_${dir})
endforeach()

set(root "${CMAKE_CURRENT_SOURCE_DIR}/..")
set(duckdb "${root}/third_party/duckdb")
set(pg_server "${pg_includedir-server}")
foreach(path "${pg_server}/postgres.h" "${pg_libdir}/postgres.lib" "${DUCKDB_BUILD_DIR}/DuckDBConfig.cmake")
    if(NOT EXISTS "${path}")
        message(FATAL_ERROR "Missing build dependency: ${path}")
    endif()
endforeach()

set(DuckDB_DIR "${DUCKDB_BUILD_DIR}")
find_package(DuckDB CONFIG REQUIRED NO_DEFAULT_PATH)

file(GLOB sources CONFIGURE_DEPENDS "${root}/src/*.cpp" "${root}/src/*/*.cpp" "${root}/src/*.c" "${root}/src/*/*.c")
# The DLL does not export all C++ APIs used by pg_duckdb. Register the same
# built-in extensions as DuckDB, leaving httpfs loadable.
add_library(pg_duckdb MODULE ${sources}
    "${DUCKDB_BUILD_DIR}/src/duckdb_static_extension_loader.c"
    "${duckdb}/extension/loader/static_extension_autoregister.cpp")
target_include_directories(pg_duckdb PRIVATE
    "${root}/include" "${DuckDB_INCLUDE_DIRS}" "${duckdb}/third_party/re2"
    "${duckdb}/third_party/fmt/include" "${pg_server}/port/win32_msvc"
    "${pg_server}/port/win32" "${pg_server}" "${pg_includedir}")
target_compile_definitions(pg_duckdb PRIVATE WINDOWS __WINDOWS__ __WIN32__ NOMINMAX DUCKDB_STATIC_BUILD
    _CRT_SECURE_NO_DEPRECATE _CRT_NONSTDC_NO_DEPRECATE)
target_compile_features(pg_duckdb PRIVATE c_std_11 cxx_std_20)
# The C-linkage SQL wrappers must catch exceptions from their C++ implementations.
target_compile_options(pg_duckdb PRIVATE /utf-8 /bigobj /MP${PG_DUCKDB_JOBS} /EHs /FIpgduckdb/msvc.hpp)
set_property(TARGET pg_duckdb PROPERTY MSVC_RUNTIME_LIBRARY MultiThreaded)
target_link_libraries(pg_duckdb PRIVATE "${pg_libdir}/postgres.lib"
    duckdb_httplib duckdb_loadable_extensions core_functions_extension
    parquet_extension json_extension icu_extension duckdb_static)
