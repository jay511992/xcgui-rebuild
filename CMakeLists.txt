cmake_minimum_required(VERSION 3.20)
project(XCGUI_rebuild LANGUAGES CXX)

if(NOT MSVC)
    message(FATAL_ERROR "XCGUI requires the MSVC x64 toolchain.")
endif()
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "XCGUI requires a 64-bit build.")
endif()

set(CMAKE_CXX_STANDARD 17)

set(XCGUI_ORIGINAL_DLL_PATH "" CACHE FILEPATH "Optional local input for isolated comparison tests")
set(XCGUI_REFERENCE_SHA256 "" CACHE STRING "Expected SHA-256 of that comparison input")
if(XCGUI_ORIGINAL_DLL_PATH OR XCGUI_REFERENCE_SHA256)
    string(LENGTH "${XCGUI_REFERENCE_SHA256}" reference_sha256_length)
    if(NOT IS_ABSOLUTE "${XCGUI_ORIGINAL_DLL_PATH}" OR
       NOT EXISTS "${XCGUI_ORIGINAL_DLL_PATH}" OR
       NOT reference_sha256_length EQUAL 64 OR
       NOT XCGUI_REFERENCE_SHA256 MATCHES "^[0-9a-f]+$")
        message(FATAL_ERROR "Isolated comparisons require an existing absolute input path and its expected lowercase SHA-256.")
    endif()
    file(TO_CMAKE_PATH "${XCGUI_ORIGINAL_DLL_PATH}" XCGUI_ORIGINAL_DLL_PATH)
    add_compile_definitions("XCGUI_REFERENCE_SHA256=\"${XCGUI_REFERENCE_SHA256}\"")
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(XCGUI_rebuilt SHARED
    src/temp_object.cpp
    src/temp_api_template.cpp
    src/temp_api_node.cpp
    src/temp_api_list.cpp
    src/temp_xml.cpp
    src/temp_api_load.cpp
    src/resource_file.cpp
    src/core_utils.cpp
    src/core_messages.cpp
    src/window_timers.cpp
    src/window_state.cpp
    src/core_loader.cpp
    src/ease.cpp
    src/object_model.cpp
    src/anima.cpp
    src/anima_engine.cpp
    src/anima_items.cpp
    src/font_model.cpp
    src/font_private_dwrite.cpp
    src/font_render.cpp
    src/text_measure.cpp
    src/debug_output.cpp
    src/init_core.cpp
    src/window_core.cpp
    src/draw_core.cpp
)
target_link_libraries(XCGUI_rebuilt PRIVATE shlwapi gdi32 user32 gdiplus msimg32)

target_include_directories(XCGUI_rebuilt PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(XCGUI_rebuilt PRIVATE
    XCGUI_TEMP_BUILD
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
)
target_compile_options(XCGUI_rebuilt PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_options(XCGUI_rebuilt PRIVATE
    "/DEF:${CMAKE_CURRENT_SOURCE_DIR}/src/exports.def"
)
set_target_properties(XCGUI_rebuilt PROPERTIES
    OUTPUT_NAME "XCGUI_rebuilt"
    PREFIX ""
    WINDOWS_EXPORT_ALL_SYMBOLS OFF
)

add_executable(xcgui_temp_test tests/temp_api_test.cpp)
target_include_directories(xcgui_temp_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_temp_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_temp_test PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_temp_test PRIVATE XCGUI_rebuilt psapi)

enable_testing()
add_test(NAME xcgui_temp_test COMMAND xcgui_temp_test)

add_executable(xcgui_xml_test tests/temp_xml_test.cpp)
target_include_directories(xcgui_xml_test PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)
target_compile_definitions(xcgui_xml_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_xml_test PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_xml_test PRIVATE XCGUI_rebuilt psapi)
add_custom_command(TARGET xcgui_xml_test POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        "$<TARGET_FILE_DIR:xcgui_xml_test>/fixtures"
)
add_test(NAME xcgui_xml_test COMMAND xcgui_xml_test)

add_executable(xcgui_utility_test tests/core_utility_test.cpp)
target_include_directories(xcgui_utility_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_utility_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_utility_test PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_utility_test PRIVATE XCGUI_rebuilt psapi)
add_test(NAME xcgui_utility_test COMMAND xcgui_utility_test)

add_executable(xcgui_utility_original_probe tests/core_utility_test.cpp)
target_include_directories(xcgui_utility_original_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_utility_original_probe PRIVATE XCGUI_ORIGINAL_ORACLE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_utility_original_probe PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_utility_original_probe PRIVATE psapi)

add_executable(xcgui_abi_header_test tests/abi_header_test.cpp)
target_include_directories(xcgui_abi_header_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_options(xcgui_abi_header_test PRIVATE /W4 /permissive- /EHsc /utf-8)
add_test(NAME xcgui_abi_header_test COMMAND xcgui_abi_header_test)

add_executable(xcgui_ease_test tests/ease_test.cpp)
target_include_directories(xcgui_ease_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_ease_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_ease_test PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_ease_test PRIVATE XCGUI_rebuilt psapi)
add_test(NAME xcgui_ease_test COMMAND xcgui_ease_test)

add_executable(xcgui_ease_original_probe tests/ease_test.cpp)
target_include_directories(xcgui_ease_original_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_ease_original_probe PRIVATE XCGUI_ORIGINAL_ORACLE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_ease_original_probe PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_ease_original_probe PRIVATE psapi)
add_test(NAME xcgui_ease_original_probe COMMAND xcgui_ease_original_probe)

add_executable(xcgui_loader_path_test tests/loader_path_test.cpp)
target_include_directories(xcgui_loader_path_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_loader_path_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_loader_path_test PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_loader_path_test PRIVATE XCGUI_rebuilt psapi)
add_test(NAME xcgui_loader_path_test COMMAND xcgui_loader_path_test)

add_executable(xcgui_loader_path_original_probe tests/loader_path_test.cpp)
target_include_directories(xcgui_loader_path_original_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_loader_path_original_probe PRIVATE XCGUI_ORIGINAL_ORACLE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_loader_path_original_probe PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_loader_path_original_probe PRIVATE psapi)
add_test(NAME xcgui_loader_path_original_probe COMMAND xcgui_loader_path_original_probe)

add_executable(xcgui_object_model_test tests/object_model_test.cpp)
target_include_directories(xcgui_object_model_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_object_model_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_object_model_test PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_object_model_test PRIVATE XCGUI_rebuilt psapi)
add_test(NAME xcgui_object_model_test COMMAND xcgui_object_model_test)

add_executable(xcgui_object_model_original_probe tests/object_model_test.cpp)
target_include_directories(xcgui_object_model_original_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_object_model_original_probe PRIVATE XCGUI_ORIGINAL_ORACLE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_object_model_original_probe PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_object_model_original_probe PRIVATE psapi)
add_test(NAME xcgui_object_model_original_probe COMMAND xcgui_object_model_original_probe)

add_executable(xcgui_font_test tests/font_test.cpp)
target_include_directories(xcgui_font_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_font_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_font_test PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_font_test PRIVATE XCGUI_rebuilt psapi gdi32 user32)
add_test(NAME xcgui_font_test COMMAND xcgui_font_test)

add_executable(xcgui_font_original_probe tests/font_test.cpp)
target_include_directories(xcgui_font_original_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_font_original_probe PRIVATE XCGUI_ORIGINAL_ORACLE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_font_original_probe PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_font_original_probe PRIVATE psapi gdi32 user32)
add_test(NAME xcgui_font_original_probe COMMAND xcgui_font_original_probe)

add_executable(xcgui_font_sources_test tests/font_sources_test.cpp)
target_include_directories(xcgui_font_sources_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_font_sources_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_font_sources_test PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_font_sources_test PRIVATE XCGUI_rebuilt psapi gdiplus gdi32 user32 bcrypt)
add_test(NAME xcgui_font_sources_test COMMAND xcgui_font_sources_test)

add_executable(xcgui_font_sources_original_probe tests/font_sources_test.cpp)
target_include_directories(xcgui_font_sources_original_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_font_sources_original_probe PRIVATE XCGUI_ORIGINAL_ORACLE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_font_sources_original_probe PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_font_sources_original_probe PRIVATE psapi gdiplus gdi32 user32 bcrypt)
add_test(NAME xcgui_font_sources_original_probe COMMAND xcgui_font_sources_original_probe)
set_tests_properties(xcgui_font_sources_test xcgui_font_sources_original_probe PROPERTIES TIMEOUT 60)

add_executable(xcgui_text_measure_test tests/text_measure_test.cpp)
target_include_directories(xcgui_text_measure_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_text_measure_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_text_measure_test PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_text_measure_test PRIVATE XCGUI_rebuilt psapi gdiplus gdi32 user32 bcrypt)
add_test(NAME xcgui_text_measure_test COMMAND xcgui_text_measure_test)

add_executable(xcgui_text_measure_original_probe tests/text_measure_test.cpp)
target_include_directories(xcgui_text_measure_original_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_text_measure_original_probe PRIVATE XCGUI_ORIGINAL_ORACLE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_text_measure_original_probe PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_text_measure_original_probe PRIVATE psapi gdiplus gdi32 user32 bcrypt)
add_test(NAME xcgui_text_measure_original_probe COMMAND xcgui_text_measure_original_probe)
set_tests_properties(xcgui_text_measure_test xcgui_text_measure_original_probe PROPERTIES TIMEOUT 60)

add_executable(xcgui_default_font_unload_test tests/default_font_unload_test.cpp)
target_include_directories(xcgui_default_font_unload_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_default_font_unload_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_default_font_unload_test PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_default_font_unload_test PRIVATE psapi user32 bcrypt)
add_dependencies(xcgui_default_font_unload_test XCGUI_rebuilt)
add_test(NAME xcgui_default_font_unload_test COMMAND xcgui_default_font_unload_test)
set_tests_properties(xcgui_default_font_unload_test PROPERTIES TIMEOUT 60)

# 134-export increment: real-clock animation lifecycle plus isolated observations.
add_executable(xcgui_anima_lifecycle_test tests/anima_lifecycle_test.cpp)
target_include_directories(xcgui_anima_lifecycle_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_anima_lifecycle_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_anima_lifecycle_test PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_anima_lifecycle_test PRIVATE XCGUI_rebuilt psapi)
add_test(NAME xcgui_anima_lifecycle_test COMMAND xcgui_anima_lifecycle_test)

add_executable(xcgui_anima_state_test tests/anima_state_test.cpp)
target_include_directories(xcgui_anima_state_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_anima_state_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_anima_state_test PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_anima_state_test PRIVATE XCGUI_rebuilt psapi)
add_test(NAME xcgui_anima_state_test COMMAND xcgui_anima_state_test)

add_executable(xcgui_anima_state_original_probe tests/anima_state_test.cpp)
target_include_directories(xcgui_anima_state_original_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_anima_state_original_probe PRIVATE XCGUI_ORIGINAL_ORACLE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_anima_state_original_probe PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_anima_state_original_probe PRIVATE psapi)

# 138-export increment: debug output capture plus isolated observations.
add_executable(xcgui_debug_test tests/debug_output_test.cpp)
target_include_directories(xcgui_debug_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_debug_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_debug_test PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_debug_test PRIVATE XCGUI_rebuilt psapi)
add_test(NAME xcgui_debug_test COMMAND xcgui_debug_test)

add_executable(xcgui_debug_original_probe tests/debug_output_test.cpp)
target_include_directories(xcgui_debug_original_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_debug_original_probe PRIVATE XCGUI_ORIGINAL_ORACLE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_debug_original_probe PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_debug_original_probe PRIVATE psapi)
add_test(NAME xcgui_debug_original_probe COMMAND xcgui_debug_original_probe)

# 142-export increment: core initialization state machine plus isolated observations.
add_executable(xcgui_init_test tests/init_core_test.cpp)
target_include_directories(xcgui_init_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_init_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_init_test PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_init_test PRIVATE XCGUI_rebuilt psapi gdiplus)
add_test(NAME xcgui_init_test COMMAND xcgui_init_test)

add_executable(xcgui_init_original_probe tests/init_core_test.cpp)
target_include_directories(xcgui_init_original_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_init_original_probe PRIVATE XCGUI_ORIGINAL_ORACLE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_init_original_probe PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_init_original_probe PRIVATE psapi gdiplus)
add_test(NAME xcgui_init_original_probe COMMAND xcgui_init_original_probe)
set_tests_properties(xcgui_init_test xcgui_init_original_probe PROPERTIES TIMEOUT 120)
set_tests_properties(xcgui_debug_test xcgui_debug_original_probe PROPERTIES TIMEOUT 60)
add_test(NAME xcgui_anima_state_original_probe COMMAND xcgui_anima_state_original_probe)
set_tests_properties(xcgui_anima_lifecycle_test xcgui_anima_state_test xcgui_anima_state_original_probe PROPERTIES TIMEOUT 120)

# 146-export increment: Direct2D backend queries plus the plug-in DLL loader. The fixture DLL is a
# real LoadLibrary target whose "LoadDll" export counts its own invocations.
add_library(xcgui_load_dll_fixture SHARED tests/load_dll_fixture.cpp)
target_compile_definitions(xcgui_load_dll_fixture PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_load_dll_fixture PRIVATE /W4 /permissive- /EHsc /utf-8)

add_executable(xcgui_factory_test tests/d2d_factory_test.cpp)
target_include_directories(xcgui_factory_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_factory_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_factory_test PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_factory_test PRIVATE XCGUI_rebuilt psapi)
add_dependencies(xcgui_factory_test xcgui_load_dll_fixture)
add_test(NAME xcgui_factory_test COMMAND xcgui_factory_test)

add_executable(xcgui_factory_original_probe tests/d2d_factory_test.cpp)
target_include_directories(xcgui_factory_original_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_factory_original_probe PRIVATE XCGUI_ORIGINAL_ORACLE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_factory_original_probe PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_factory_original_probe PRIVATE psapi)
add_dependencies(xcgui_factory_original_probe xcgui_load_dll_fixture)
add_test(NAME xcgui_factory_original_probe COMMAND xcgui_factory_original_probe)
set_tests_properties(xcgui_factory_test xcgui_factory_original_probe PROPERTIES TIMEOUT 60)


# 165-export increment: window object core (create/destroy/identity/geometry/visibility/mapping).
add_executable(xcgui_window_test tests/window_core_test.cpp)
target_include_directories(xcgui_window_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_window_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_window_test PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_window_test PRIVATE XCGUI_rebuilt psapi)
add_test(NAME xcgui_window_test COMMAND xcgui_window_test)

add_executable(xcgui_window_original_probe tests/window_core_test.cpp)
target_include_directories(xcgui_window_original_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_window_original_probe PRIVATE XCGUI_ORIGINAL_ORACLE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_window_original_probe PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_window_original_probe PRIVATE psapi)
add_test(NAME xcgui_window_original_probe COMMAND xcgui_window_original_probe)
set_tests_properties(xcgui_window_test xcgui_window_original_probe PROPERTIES TIMEOUT 60)

# 173-export increment: HDRAW canvas core (create on a caller DC, HDC access, brush offset, aliases).
add_executable(xcgui_draw_test tests/draw_core_test.cpp)
target_include_directories(xcgui_draw_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_draw_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_draw_test PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_draw_test PRIVATE XCGUI_rebuilt psapi)
add_test(NAME xcgui_draw_test COMMAND xcgui_draw_test)

add_executable(xcgui_draw_original_probe tests/draw_core_test.cpp)
target_include_directories(xcgui_draw_original_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_draw_original_probe PRIVATE XCGUI_ORIGINAL_ORACLE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_draw_original_probe PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_draw_original_probe PRIVATE psapi)
add_test(NAME xcgui_draw_original_probe COMMAND xcgui_draw_original_probe)
set_tests_properties(xcgui_draw_test xcgui_draw_original_probe PROPERTIES TIMEOUT 60)

# Real GDI pixels/state/ownership: same official types, isolated original oracle.
add_executable(xcgui_draw_gdi_test tests/draw_gdi_test.cpp)
target_include_directories(xcgui_draw_gdi_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_draw_gdi_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_draw_gdi_test PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_draw_gdi_test PRIVATE XCGUI_rebuilt psapi gdi32 user32 gdiplus bcrypt msimg32)
add_test(NAME xcgui_draw_gdi_test COMMAND xcgui_draw_gdi_test)

add_executable(xcgui_draw_gdi_original_probe tests/draw_gdi_test.cpp)
target_include_directories(xcgui_draw_gdi_original_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_draw_gdi_original_probe PRIVATE XCGUI_ORIGINAL_ORACLE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_draw_gdi_original_probe PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_draw_gdi_original_probe PRIVATE psapi gdi32 user32 gdiplus bcrypt msimg32)
add_test(NAME xcgui_draw_gdi_original_probe COMMAND xcgui_draw_gdi_original_probe)
set_tests_properties(xcgui_draw_gdi_test xcgui_draw_gdi_original_probe PROPERTIES TIMEOUT 60)

# Isolated DPI probe and normal geometry regression share one source file.
add_executable(xcgui_window_dpi_test tests/window_dpi_test.cpp)
target_include_directories(xcgui_window_dpi_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_window_dpi_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX "XCGUI_ORIGINAL_DLL_PATH=L\"${XCGUI_ORIGINAL_DLL_PATH}\"")
target_compile_options(xcgui_window_dpi_test PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_window_dpi_test PRIVATE XCGUI_rebuilt psapi user32 bcrypt)
add_test(NAME xcgui_window_dpi_test COMMAND xcgui_window_dpi_test)

add_executable(xcgui_window_dpi_original_probe tests/window_dpi_test.cpp)
target_include_directories(xcgui_window_dpi_original_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_window_dpi_original_probe PRIVATE XCGUI_ORIGINAL_ORACLE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX "XCGUI_ORIGINAL_DLL_PATH=L\"${XCGUI_ORIGINAL_DLL_PATH}\"")
target_compile_options(xcgui_window_dpi_original_probe PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_window_dpi_original_probe PRIVATE psapi user32 bcrypt)
# CTest owns the rebuilt test. The hash-gated oracle is deliberately only run by
# the scoped/public comparison entry point, never mixed with the rebuilt process.
set_tests_properties(xcgui_window_dpi_test PROPERTIES TIMEOUT 60)

# GDI+ state/primitive batch: public LIB calls, isolated approved original,
# independent native controls, and an executable with no static rebuilt import.
foreach(mode IN ITEMS test original_probe native_probe unload_test)
    set(target "xcgui_draw_gdiplus_${mode}")
    add_executable(${target} tests/draw_gdiplus_test.cpp)
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
        "XCGUI_ORIGINAL_DLL_PATH=L\"${XCGUI_ORIGINAL_DLL_PATH}\"")
    target_compile_options(${target} PRIVATE /W4 /permissive- /EHsc /utf-8)
    target_link_libraries(${target} PRIVATE psapi gdi32 user32 gdiplus bcrypt)
    if(mode STREQUAL "test")
        target_link_libraries(${target} PRIVATE XCGUI_rebuilt)
        add_test(NAME ${target} COMMAND ${target})
    elseif(mode STREQUAL "original_probe")
        target_compile_definitions(${target} PRIVATE XCGUI_ORIGINAL_ORACLE)
    elseif(mode STREQUAL "native_probe")
        target_compile_definitions(${target} PRIVATE XCGUI_NATIVE_GDIPLUS)
    else()
        target_compile_definitions(${target} PRIVATE XCGUI_DYNAMIC_GDIPLUS)
        add_dependencies(${target} XCGUI_rebuilt)
        add_test(NAME ${target} COMMAND ${target})
    endif()
endforeach()
set_tests_properties(xcgui_draw_gdiplus_test xcgui_draw_gdiplus_unload_test PROPERTIES TIMEOUT 60)
add_test(NAME xcgui_draw_gdiplus_d2d_no_startup COMMAND xcgui_draw_gdiplus_test --d2d-probe)
add_test(NAME xcgui_draw_gdiplus_d2d_caller_startup COMMAND xcgui_draw_gdiplus_test --d2d-probe --caller-gdiplus)
set_tests_properties(xcgui_draw_gdiplus_d2d_no_startup xcgui_draw_gdiplus_d2d_caller_startup
    PROPERTIES TIMEOUT 60)

# Accepted names must resolve to the same address using their original ordinal.
add_executable(xcgui_ordinal_load_test tests/ordinal_load_test.cpp)
target_compile_options(xcgui_ordinal_load_test PRIVATE /W4 /permissive- /utf-8)
target_link_libraries(xcgui_ordinal_load_test PRIVATE psapi)
add_dependencies(xcgui_ordinal_load_test XCGUI_rebuilt)
add_test(NAME xcgui_ordinal_load_test COMMAND xcgui_ordinal_load_test)

# Python runs the fixture generators at configure time and the verification tools in CTest.
if(NOT DEFINED XCGUI_VERIFY_PYTHON)
    find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
    set(XCGUI_VERIFY_PYTHON "${Python3_EXECUTABLE}")
elseif(NOT EXISTS "${XCGUI_VERIFY_PYTHON}")
    message(FATAL_ERROR "XCGUI_VERIFY_PYTHON must point to an installed Python interpreter")
endif()
add_test(NAME xcgui_tool_contract_tests
    COMMAND "${XCGUI_VERIFY_PYTHON}" -B -m unittest discover
            -s "${CMAKE_CURRENT_SOURCE_DIR}/tests" -p "test_*.py" -v)
set_tests_properties(xcgui_ordinal_load_test PROPERTIES TIMEOUT 60)
# The complete 331-test tool suite hit the ordinal smoke's 60-second budget
# during public acceptance; keep its discovery and checks intact.
set_tests_properties(xcgui_tool_contract_tests PROPERTIES TIMEOUT 180)

# Coordinate helpers and color fills: normal imports rebuilt LIB; original stays isolated.
foreach(mode IN ITEMS test original_probe)
    set(target "xcgui_draw_helpers_${mode}")
    add_executable(${target} tests/draw_helpers_test.cpp)
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
    target_link_libraries(${target} PRIVATE psapi gdi32 user32 gdiplus bcrypt)
    if(mode STREQUAL "test")
        target_link_libraries(${target} PRIVATE XCGUI_rebuilt)
        add_test(NAME ${target} COMMAND ${target} --case coords)
        add_test(NAME xcgui_draw_helpers_fill_color_test COMMAND ${target} --case fill-color)
        set_tests_properties(xcgui_draw_helpers_fill_color_test PROPERTIES TIMEOUT 60)
        set_tests_properties(${target} PROPERTIES TIMEOUT 60)
    else()
        target_compile_definitions(${target} PRIVATE XCGUI_ORIGINAL_ORACLE)
    endif()
endforeach()

# SDK message bridge: real HWND callback/queue tests and a separate hash-gated oracle.
foreach(mode IN ITEMS test original_probe)
    set(target "xcgui_core_messages_${mode}")
    add_executable(${target} tests/core_messages_test.cpp)
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
        "XCGUI_ORIGINAL_DLL_PATH=L\"${XCGUI_ORIGINAL_DLL_PATH}\"")
    target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
    target_link_libraries(${target} PRIVATE psapi user32 bcrypt)
    if(mode STREQUAL "test")
        target_link_libraries(${target} PRIVATE XCGUI_rebuilt)
        add_test(NAME ${target} COMMAND ${target})
        set_tests_properties(${target} PROPERTIES TIMEOUT 30)
    else()
        target_compile_definitions(${target} PRIVATE XCGUI_ORIGINAL_ORACLE)
    endif()
endforeach()

# SDK window timers: shared real-WM_TIMER fixture, normal LIB and isolated original.
foreach(mode IN ITEMS test original_probe)
    set(target "xcgui_window_timers_${mode}")
    add_executable(${target} tests/window_timers_test.cpp)
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
        "XCGUI_ORIGINAL_DLL_PATH=L\"${XCGUI_ORIGINAL_DLL_PATH}\"")
    target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
    target_link_libraries(${target} PRIVATE psapi user32 bcrypt)
    if(mode STREQUAL "test")
        target_link_libraries(${target} PRIVATE XCGUI_rebuilt)
        add_test(NAME ${target} COMMAND ${target})
        set_tests_properties(${target} PROPERTIES TIMEOUT 30)
    else()
        target_compile_definitions(${target} PRIVATE XCGUI_ORIGINAL_ORACLE)
    endif()
endforeach()

# SDK window state: real max/restore/topmost and isolated original.
foreach(mode IN ITEMS test original_probe)
    set(target "xcgui_window_state_${mode}")
    add_executable(${target} tests/window_state_test.cpp)
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
        "XCGUI_ORIGINAL_DLL_PATH=L\"${XCGUI_ORIGINAL_DLL_PATH}\"")
    target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
    target_link_libraries(${target} PRIVATE psapi user32 bcrypt)
    if(mode STREQUAL "test")
        target_link_libraries(${target} PRIVATE XCGUI_rebuilt)
        add_test(NAME ${target} COMMAND ${target})
        set_tests_properties(${target} PROPERTIES TIMEOUT 30)
    else()
        target_compile_definitions(${target} PRIVATE XCGUI_ORIGINAL_ORACLE)
    endif()
endforeach()


# W09 adapter data implementation and isolated/package consumer.
target_sources(XCGUI_rebuilt PRIVATE
    src/adapters/adapter_model.cpp
    src/adapters/xadmap.cpp
    src/adapters/xadtable.cpp)
add_executable(xcgui_adapter_data_test tests/adapter_data_test.cpp)
target_include_directories(xcgui_adapter_data_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_adapter_data_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_adapter_data_test PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_adapter_data_test PRIVATE psapi bcrypt)
add_test(NAME xcgui_adapter_data_test COMMAND xcgui_adapter_data_test --dll $<TARGET_FILE:XCGUI_rebuilt>)
add_executable(xcgui_adapter_package_test tests/adapter_package_test.cpp)
target_include_directories(xcgui_adapter_package_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_adapter_package_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_adapter_package_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_adapter_package_test PRIVATE XCGUI_rebuilt psapi)
add_test(NAME xcgui_adapter_package_test COMMAND xcgui_adapter_package_test)
set_tests_properties(xcgui_adapter_data_test xcgui_adapter_package_test PROPERTIES TIMEOUT 30)
add_test(NAME xcgui_adapter_data_oracle
    COMMAND "${XCGUI_VERIFY_PYTHON}" -Xutf8 -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_adapter_data_oracle.py"
        --probe $<TARGET_FILE:xcgui_adapter_data_test>
        --original-dll "${XCGUI_ORIGINAL_DLL_PATH}"
        --rebuilt-dll $<TARGET_FILE:XCGUI_rebuilt>
        --evidence-dir "${CMAKE_CURRENT_BINARY_DIR}/adapter-oracle")
set_tests_properties(xcgui_adapter_data_oracle PROPERTIES TIMEOUT 60)

target_sources(XCGUI_rebuilt PRIVATE src/window_ops.cpp)
target_link_libraries(XCGUI_rebuilt PRIVATE shell32)

# W03 native window operations: no static DLL import; exact explicit paths.
add_executable(xcgui_window_ops_test tests/window_ops_test.cpp)
target_include_directories(xcgui_window_ops_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_window_ops_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_window_ops_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_window_ops_test PRIVATE psapi user32 gdi32 bcrypt imm32 shell32)
add_test(NAME xcgui_window_ops_test COMMAND xcgui_window_ops_test --rebuilt "$<TARGET_FILE:XCGUI_rebuilt>")
set_tests_properties(xcgui_window_ops_test PROPERTIES TIMEOUT 30)
add_executable(xcgui_window_ops_link_test tests/window_ops_link_test.cpp)
target_include_directories(xcgui_window_ops_link_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_window_ops_link_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_window_ops_link_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_window_ops_link_test PRIVATE XCGUI_rebuilt user32)
add_test(NAME xcgui_window_ops_link_test COMMAND xcgui_window_ops_link_test)

add_executable(xcgui_window_lifetime_test tests/window_lifetime_test.cpp)
target_include_directories(xcgui_window_lifetime_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_window_lifetime_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_window_lifetime_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_window_lifetime_test PRIVATE psapi user32 imm32 bcrypt)
add_test(NAME xcgui_window_lifetime_test COMMAND xcgui_window_lifetime_test --dll "$<TARGET_FILE:XCGUI_rebuilt>")
set_tests_properties(xcgui_window_lifetime_test PROPERTIES TIMEOUT 30)

# Image foundation probes keep native COM headers in a separate translation unit.
add_executable(xcgui_image_data_test tests/image_data_test.cpp tests/image_native_test.cpp)
target_include_directories(xcgui_image_data_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_image_data_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_image_data_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_image_data_test PRIVATE gdiplus windowscodecs ole32 psapi bcrypt)

target_sources(XCGUI_rebuilt PRIVATE src/images/image_model.cpp src/images/native_pixels.cpp src/images/natural_renderer.cpp)
target_link_libraries(XCGUI_rebuilt PRIVATE windowscodecs ole32 d3d11 d2d1)
add_executable(xcgui_image_unload_test tests/image_unload_test.cpp tests/image_native_test.cpp)
target_include_directories(xcgui_image_unload_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_image_unload_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_image_unload_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_image_unload_test PRIVATE gdiplus windowscodecs ole32 psapi bcrypt)
add_executable(xcgui_image_package_test tests/image_data_test.cpp tests/image_native_test.cpp)
target_include_directories(xcgui_image_package_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_image_package_test PRIVATE IMAGE_LINKED_CONSUMER UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_image_package_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_image_package_test PRIVATE XCGUI_rebuilt gdiplus windowscodecs ole32 psapi bcrypt)
foreach(backend IN ITEMS gdi d2d)
    add_test(NAME xcgui_image_data_${backend} COMMAND xcgui_image_data_test --rebuilt "$<TARGET_FILE:XCGUI_rebuilt>" ${backend} data)
    add_test(NAME xcgui_image_resources_${backend} COMMAND xcgui_image_data_test --rebuilt "$<TARGET_FILE:XCGUI_rebuilt>" ${backend} resources)
    add_test(NAME xcgui_image_unload_${backend} COMMAND xcgui_image_unload_test "$<TARGET_FILE:XCGUI_rebuilt>" ${backend})
    add_test(NAME xcgui_image_package_${backend} COMMAND xcgui_image_package_test ${backend})
endforeach()

# Append in the parent CMake after the existing DLL and enable_testing().
add_executable(xcgui_image_registry_growth_test tests/image_registry_growth_test.cpp tests/image_native_test.cpp)
target_include_directories(xcgui_image_registry_growth_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_image_registry_growth_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_image_registry_growth_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_image_registry_growth_test PRIVATE gdiplus windowscodecs ole32 psapi bcrypt)
foreach(backend IN ITEMS gdi d2d)
    add_test(NAME xcgui_image_registry_growth_${backend} COMMAND xcgui_image_registry_growth_test --rebuilt "$<TARGET_FILE:XCGUI_rebuilt>" ${backend})
endforeach()

add_executable(xcgui_registry_growth_test tests/registry_growth_test.cpp src/object_model.cpp)
target_include_directories(xcgui_registry_growth_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_registry_growth_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_registry_growth_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
add_test(NAME xcgui_registry_growth_test COMMAND xcgui_registry_growth_test)

# Fault injection stays in a separate executable; the product DLL is untouched.
target_sources(XCGUI_rebuilt PRIVATE src/adapters/xadlistview.cpp src/element_model.cpp src/template_snapshot.cpp src/widgets/listview_model.cpp)
get_target_property(image_publication_sources XCGUI_rebuilt SOURCES)
list(REMOVE_ITEM image_publication_sources src/object_model.cpp)
add_library(xcgui_image_registry_actual OBJECT src/object_model.cpp)
target_compile_definitions(xcgui_image_registry_actual PRIVATE RegisterObject=RegisterObjectActual UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(xcgui_image_registry_actual PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_options(xcgui_image_registry_actual PRIVATE /W4 /permissive- /EHsc /utf-8)
add_library(xcgui_image_publication_subject STATIC ${image_publication_sources} $<TARGET_OBJECTS:xcgui_image_registry_actual>)
target_include_directories(xcgui_image_publication_subject PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_image_publication_subject PRIVATE XCGUI_TEMP_BUILD UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_image_publication_subject PRIVATE /W4 /permissive- /EHsc /utf-8)
get_target_property(image_publication_libraries XCGUI_rebuilt LINK_LIBRARIES)
target_link_libraries(xcgui_image_publication_subject PRIVATE ${image_publication_libraries})
add_executable(xcgui_image_publication_failure_test tests/image_publication_failure_test.cpp tests/image_native_test.cpp)
target_include_directories(xcgui_image_publication_failure_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_image_publication_failure_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_image_publication_failure_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_image_publication_failure_test PRIVATE xcgui_image_publication_subject gdiplus windowscodecs ole32 psapi bcrypt)
add_test(NAME xcgui_image_publication_failure_test COMMAND xcgui_image_publication_failure_test)

# Append after the accepted image publication targets in the public CMakeLists.
enable_language(RC)
add_library(xcgui_image_inputs_resources SHARED tests/image_inputs_fixtures/dll.rc)
set_target_properties(xcgui_image_inputs_resources PROPERTIES LINKER_LANGUAGE CXX)
target_link_options(xcgui_image_inputs_resources PRIVATE /NOENTRY)
target_include_directories(xcgui_image_inputs_resources PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_inputs_fixtures")

foreach(target IN ITEMS xcgui_image_inputs_test xcgui_image_inputs_package_test xcgui_image_inputs_publication_test)
    if(target STREQUAL "xcgui_image_inputs_publication_test")
        add_executable(${target} tests/image_inputs_publication_test.cpp tests/image_inputs_fixtures/exe.rc)
        target_link_libraries(${target} PRIVATE xcgui_image_publication_subject)
    else()
        add_executable(${target} tests/image_inputs_test.cpp tests/image_inputs_native.cpp tests/image_inputs_fixtures/exe.rc)
    endif()
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_inputs_fixtures")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_options(${target} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:/W4;/WX;/permissive-;/EHsc;/utf-8>")
    target_link_libraries(${target} PRIVATE gdiplus windowscodecs ole32 psapi bcrypt)
endforeach()
target_compile_definitions(xcgui_image_inputs_package_test PRIVATE IMAGE_INPUTS_LINKED)
target_link_libraries(xcgui_image_inputs_package_test PRIVATE XCGUI_rebuilt)
add_test(NAME xcgui_image_inputs_publication COMMAND xcgui_image_inputs_publication_test)
add_executable(xcgui_listview_publication_test tests/listview_publication_test.cpp)
target_include_directories(xcgui_listview_publication_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_listview_publication_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_listview_publication_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_listview_publication_test PRIVATE xcgui_image_publication_subject user32 gdi32 imm32 psapi bcrypt)
add_test(NAME xcgui_listview_publication COMMAND xcgui_listview_publication_test)
add_test(NAME xcgui_image_inputs_comparator COMMAND "${XCGUI_VERIFY_PYTHON}" -B -m unittest discover -s "${CMAKE_CURRENT_SOURCE_DIR}/tests" -p test_image_inputs_oracle.py)
foreach(backend IN ITEMS gdi d2d)
    foreach(mode IN ITEMS contract cycles retained resource-unload unload retained-unload)
        add_test(NAME xcgui_image_inputs_${backend}_${mode} COMMAND xcgui_image_inputs_test
            --rebuilt "$<TARGET_FILE:XCGUI_rebuilt>" ${backend}
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_inputs_fixtures"
            "$<TARGET_FILE:xcgui_image_inputs_resources>" ${mode})
    endforeach()
    add_test(NAME xcgui_image_inputs_package_${backend} COMMAND xcgui_image_inputs_package_test
        ${backend} "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_inputs_fixtures" "$<TARGET_FILE:xcgui_image_inputs_resources>")
endforeach()

# Scoped binding probe: no XCGUI import library.
add_executable(xcgui_listview_binding_probe tests/listview_binding_probe.cpp)
target_include_directories(xcgui_listview_binding_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}/tests")
target_compile_definitions(xcgui_listview_binding_probe PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_listview_binding_probe PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_listview_binding_probe PRIVATE user32 gdi32 psapi bcrypt imm32)
add_executable(xcgui_listview_completion_probe tests/listview_completion_probe.cpp)
target_include_directories(xcgui_listview_completion_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}/tests")
target_compile_definitions(xcgui_listview_completion_probe PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_listview_completion_probe PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_listview_completion_probe PRIVATE user32 gdi32 psapi bcrypt imm32)
add_test(NAME xcgui_listview_growth COMMAND xcgui_listview_completion_probe
    "$<TARGET_FILE:XCGUI_rebuilt>" "${CMAKE_CURRENT_BINARY_DIR}/listview-growth" growth)


# Scoped grouped data regressions reuse their accepted original fixture.
add_executable(xcgui_grouped_data_test tests/grouped_data_test.cpp)
target_include_directories(xcgui_grouped_data_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_grouped_data_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_grouped_data_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_grouped_data_test PRIVATE psapi bcrypt)
add_test(NAME xcgui_grouped_data_test COMMAND xcgui_grouped_data_test --dll $<TARGET_FILE:XCGUI_rebuilt>)
add_executable(xcgui_grouped_package_test tests/grouped_data_test.cpp)
target_include_directories(xcgui_grouped_package_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_grouped_package_test PRIVATE GROUPED_LINKED_CONSUMER UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_grouped_package_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_grouped_package_test PRIVATE XCGUI_rebuilt psapi bcrypt)
add_test(NAME xcgui_grouped_package_test COMMAND xcgui_grouped_package_test --linked $<TARGET_FILE:XCGUI_rebuilt>)
add_test(NAME xcgui_grouped_comparator_test COMMAND "${XCGUI_VERIFY_PYTHON}" -Xutf8 -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_grouped_data_oracle.py")
add_test(NAME xcgui_binding_comparator_test COMMAND "${XCGUI_VERIFY_PYTHON}" -Xutf8 -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_listview_binding_comparator.py")

# TDD probe for the next ListView adapter text/image export batch.
foreach(target IN ITEMS xcgui_image_center_test xcgui_image_center_package_test)
    add_executable(${target} tests/image_center_test.cpp tests/image_native_test.cpp)
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}/tests")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
    target_link_libraries(${target} PRIVATE user32 gdi32 imm32 psapi bcrypt gdiplus windowscodecs ole32)
endforeach()
target_compile_definitions(xcgui_image_center_package_test PRIVATE IMAGE_CENTER_LINKED)
target_link_libraries(xcgui_image_center_package_test PRIVATE XCGUI_rebuilt)
foreach(backend IN ITEMS gdi wic)
    foreach(role IN ITEMS rebuilt linked)
        set(center_probe xcgui_image_center_test)
        if(role STREQUAL "linked")
            set(center_probe xcgui_image_center_package_test)
        endif()
        add_test(NAME xcgui_image_center_${role}_${backend} COMMAND "${XCGUI_VERIFY_PYTHON}" -B
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_image_center.py"
            --probe "$<TARGET_FILE:${center_probe}>" --dll "$<TARGET_FILE:XCGUI_rebuilt>"
            --backend ${backend} --role ${role}
            --expected "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_center_expected.json"
            --evidence-dir "${CMAKE_CURRENT_BINARY_DIR}/image-center-${role}-${backend}")
    endforeach()
endforeach()
add_test(NAME xcgui_image_center_comparator COMMAND "${XCGUI_VERIFY_PYTHON}" -B -m unittest discover
    -s "${CMAKE_CURRENT_SOURCE_DIR}/tests" -p test_image_center_oracle.py)

add_executable(xcgui_image_renderer_test tests/image_renderer_test.cpp tests/image_native_test.cpp)
target_include_directories(xcgui_image_renderer_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}/tests")
target_compile_definitions(xcgui_image_renderer_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_image_renderer_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_image_renderer_test PRIVATE user32 gdi32 imm32 psapi bcrypt gdiplus windowscodecs ole32)
add_executable(xcgui_image_renderer_native_test tests/image_renderer_native_test.cpp src/images/natural_renderer.cpp)
target_include_directories(xcgui_image_renderer_native_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(xcgui_image_renderer_native_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_image_renderer_native_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_image_renderer_native_test PRIVATE user32 gdi32 gdiplus d2d1 d3d11 windowscodecs ole32)
add_test(NAME xcgui_image_renderer_native_test COMMAND xcgui_image_renderer_native_test)
foreach(backend IN ITEMS gdi wic)
    add_test(NAME xcgui_image_renderer_${backend} COMMAND "${XCGUI_VERIFY_PYTHON}" -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_image_renderer.py"
        --probe "$<TARGET_FILE:xcgui_image_renderer_test>" --dll "$<TARGET_FILE:XCGUI_rebuilt>"
        --backend ${backend} --role rebuilt
        --expected "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_renderer_expected.json"
        --evidence-dir "${CMAKE_CURRENT_BINARY_DIR}/image-renderer-${backend}")
endforeach()

add_executable(xcgui_listview_image_test tests/listview_image_test.cpp tests/image_native_test.cpp)
target_include_directories(xcgui_listview_image_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}/tests")
target_compile_definitions(xcgui_listview_image_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_listview_image_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_listview_image_test PRIVATE psapi bcrypt gdiplus windowscodecs ole32)
add_test(NAME xcgui_listview_image_data COMMAND xcgui_listview_image_test
    --rebuilt "$<TARGET_FILE:XCGUI_rebuilt>")
add_executable(xcgui_listview_image_package_test tests/listview_image_test.cpp tests/image_native_test.cpp)
target_include_directories(xcgui_listview_image_package_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}/tests")
target_compile_definitions(xcgui_listview_image_package_test PRIVATE LISTVIEW_IMAGE_LINKED UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_listview_image_package_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_listview_image_package_test PRIVATE XCGUI_rebuilt psapi bcrypt gdiplus windowscodecs ole32)
add_test(NAME xcgui_listview_image_package COMMAND xcgui_listview_image_package_test
    --rebuilt "$<TARGET_FILE:XCGUI_rebuilt>")
add_test(NAME xcgui_listview_image_comparator COMMAND "${XCGUI_VERIFY_PYTHON}" -B -m unittest discover
    -s "${CMAKE_CURRENT_SOURCE_DIR}/tests" -p test_listview_images_oracle.py)
add_executable(xcgui_listview_image_binding_probe tests/listview_image_binding_probe.cpp tests/image_native_test.cpp)
target_include_directories(xcgui_listview_image_binding_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}/tests")
target_compile_definitions(xcgui_listview_image_binding_probe PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_listview_image_binding_probe PRIVATE /W4 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_listview_image_binding_probe PRIVATE user32 gdi32 psapi bcrypt imm32 gdiplus windowscodecs ole32)
foreach(mode IN ITEMS gdi wic default-gdi default-wic)
    add_test(NAME xcgui_listview_image_binding_${mode} COMMAND xcgui_listview_image_binding_probe
        "$<TARGET_FILE:XCGUI_rebuilt>" "${CMAKE_CURRENT_BINARY_DIR}/listview-image-binding-${mode}" ${mode})
endforeach()
add_test(NAME xcgui_listview_image_binding_comparator COMMAND "${XCGUI_VERIFY_PYTHON}" -B -m unittest discover
    -s "${CMAKE_CURRENT_SOURCE_DIR}/tests" -p test_listview_image_binding_oracle.py)
add_executable(xcgui_listview_image_allocation_test tests/listview_image_allocation_test.cpp)
target_include_directories(xcgui_listview_image_allocation_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(xcgui_listview_image_allocation_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_listview_image_allocation_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_listview_image_allocation_test PRIVATE xcgui_image_publication_subject user32 gdi32 imm32 psapi bcrypt)
add_test(NAME xcgui_listview_image_allocation COMMAND xcgui_listview_image_allocation_test)

foreach(target IN ITEMS xcgui_listview_package_test xcgui_listview_unload_test)
    add_executable(${target} tests/listview_package_consumer.cpp)
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
    target_link_libraries(${target} PRIVATE user32 gdi32 imm32)
endforeach()
target_compile_definitions(xcgui_listview_package_test PRIVATE BINDING_LINKED_CONSUMER)
target_link_libraries(xcgui_listview_package_test PRIVATE XCGUI_rebuilt)
add_test(NAME xcgui_behavior_coverage_test COMMAND "${XCGUI_VERIFY_PYTHON}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_behavior_coverage.py")

# Image crop and independent native Bitmap copies.
add_executable(xcgui_image_copy_publication_test tests/image_copy_publication_test.cpp tests/image_copy_native.cpp)
target_include_directories(xcgui_image_copy_publication_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_image_copy_publication_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_image_copy_publication_test PRIVATE /W4 /WX /wd4505 /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_image_copy_publication_test PRIVATE xcgui_image_publication_subject gdiplus windowscodecs ole32 psapi bcrypt)
add_test(NAME xcgui_image_copy_publication COMMAND xcgui_image_copy_publication_test
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_inputs_fixtures/pixels.png")
add_test(NAME xcgui_image_copy_comparator COMMAND "${XCGUI_VERIFY_PYTHON}" -B -m unittest discover
    -s "${CMAKE_CURRENT_SOURCE_DIR}/tests" -p test_image_copy_oracle.py)
add_test(NAME xcgui_image_copy_edge_comparator COMMAND "${XCGUI_VERIFY_PYTHON}" -B -m unittest discover
    -s "${CMAKE_CURRENT_SOURCE_DIR}/tests" -p test_image_copy_edge.py)
foreach(target IN ITEMS xcgui_image_copy_test xcgui_image_copy_package_test)
    add_executable(${target} tests/image_copy_test.cpp tests/image_copy_native.cpp)
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_options(${target} PRIVATE /W4 /WX /wd4505 /permissive- /EHsc /utf-8)
    target_link_libraries(${target} PRIVATE gdiplus windowscodecs ole32 psapi bcrypt)
endforeach()
target_compile_definitions(xcgui_image_copy_package_test PRIVATE IMAGE_COPY_LINKED)
target_link_libraries(xcgui_image_copy_package_test PRIVATE XCGUI_rebuilt)
foreach(backend IN ITEMS gdi d2d)
    foreach(mode IN ITEMS contract retained unload retained-unload)
        add_test(NAME xcgui_image_copy_${backend}_${mode} COMMAND xcgui_image_copy_test
            "$<TARGET_FILE:XCGUI_rebuilt>" ${backend}
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_inputs_fixtures/pixels.png" ${mode} rebuilt)
    endforeach()
endforeach()


# Seven complete image entry points, using the existing text row API as setup.
foreach(target IN ITEMS xcgui_adapter_image_test xcgui_adapter_image_package_test)
    add_executable(${target} tests/adapter_image_test.cpp tests/image_native_test.cpp)
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_definitions(${target} PRIVATE ADAPTER_IMAGE_READY UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
    target_link_libraries(${target} PRIVATE psapi bcrypt gdiplus windowscodecs ole32)
endforeach()
target_compile_definitions(xcgui_adapter_image_package_test PRIVATE ADAPTER_IMAGE_LINKED)
target_link_libraries(xcgui_adapter_image_package_test PRIVATE XCGUI_rebuilt)
foreach(backend IN ITEMS gdi d2d)
    add_test(NAME xcgui_adapter_image_${backend} COMMAND xcgui_adapter_image_test --rebuilt "$<TARGET_FILE:XCGUI_rebuilt>" ${backend})
    add_test(NAME xcgui_adapter_image_package_${backend} COMMAND xcgui_adapter_image_package_test ${backend})
endforeach()

# Existing publication subject contains the same product sources, with only the
# registry definition renamed. The adapter test supplies an unchanged forwarding
# registry and owns its allocation-failure seam entirely in the executable.
add_executable(xcgui_adapter_image_failure_test tests/adapter_image_failure_test.cpp tests/image_native_test.cpp)
target_include_directories(xcgui_adapter_image_failure_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_adapter_image_failure_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_adapter_image_failure_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_adapter_image_failure_test PRIVATE xcgui_image_publication_subject gdiplus windowscodecs ole32 psapi bcrypt)
add_test(NAME xcgui_adapter_image_failure_test COMMAND xcgui_adapter_image_failure_test)

add_executable(xcgui_adapter_image_unload_test tests/adapter_image_test.cpp tests/image_native_test.cpp)
target_include_directories(xcgui_adapter_image_unload_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_adapter_image_unload_test PRIVATE ADAPTER_IMAGE_READY ADAPTER_IMAGE_UNLOAD UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_adapter_image_unload_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_adapter_image_unload_test PRIVATE psapi bcrypt gdiplus windowscodecs ole32)
foreach(backend IN ITEMS gdi d2d)
    add_test(NAME xcgui_adapter_image_unload_${backend} COMMAND xcgui_adapter_image_unload_test --rebuilt "$<TARGET_FILE:XCGUI_rebuilt>" ${backend})
endforeach()
add_test(NAME xcgui_adapter_image_comparator COMMAND "${XCGUI_VERIFY_PYTHON}" -B -m unittest discover -s "${CMAKE_CURRENT_SOURCE_DIR}/tests" -p test_adapter_images_oracle.py)

add_executable(xcgui_image_draw_modes_test tests/image_draw_modes_test.cpp tests/image_native_test.cpp)
target_include_directories(xcgui_image_draw_modes_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}/tests")
target_compile_definitions(xcgui_image_draw_modes_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_image_draw_modes_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_image_draw_modes_test PRIVATE user32 gdi32 imm32 psapi bcrypt gdiplus windowscodecs ole32)
foreach(backend IN ITEMS gdi wic)
    foreach(suite IN ITEMS legacy supplement geometry origin origin-controls)
        add_test(NAME xcgui_image_draw_modes_${backend}_${suite} COMMAND "${XCGUI_VERIFY_PYTHON}" -B
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_image_draw_modes.py"
            --probe "$<TARGET_FILE:xcgui_image_draw_modes_test>" --dll "$<TARGET_FILE:XCGUI_rebuilt>"
            --backend "${backend}" --suite "${suite}"
            --expected "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_draw_modes_expected.json"
            --evidence-dir "${CMAKE_CURRENT_BINARY_DIR}/image-draw-modes-${backend}-${suite}")
    endforeach()
endforeach()
add_test(NAME xcgui_image_draw_modes_comparator COMMAND "${XCGUI_VERIFY_PYTHON}" -B -m unittest discover
    -s "${CMAKE_CURRENT_SOURCE_DIR}/tests" -p test_image_draw_modes_oracle.py)


add_executable(xcgui_image_adaptive_inputs_test tests/image_adaptive_inputs_test.cpp
    tests/image_inputs_native.cpp tests/image_inputs_fixtures/exe.rc)
target_include_directories(xcgui_image_adaptive_inputs_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests" "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_inputs_fixtures")
target_compile_definitions(xcgui_image_adaptive_inputs_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_image_adaptive_inputs_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_image_adaptive_inputs_test PRIVATE user32 gdi32 imm32 psapi bcrypt gdiplus windowscodecs ole32)
add_dependencies(xcgui_image_adaptive_inputs_test xcgui_image_inputs_resources)
foreach(backend IN ITEMS gdi wic)
    foreach(suite IN ITEMS window resource-unload clip clip-resource-unload)
        set(expected image_adaptive_inputs_expected.json)
        if(suite MATCHES "^clip")
            set(expected image_adaptive_inputs_clip_expected.json)
        endif()
        add_test(NAME xcgui_image_adaptive_inputs_${backend}_${suite} COMMAND "${XCGUI_VERIFY_PYTHON}" -B
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_image_adaptive_inputs.py"
            --probe "$<TARGET_FILE:xcgui_image_adaptive_inputs_test>" --dll "$<TARGET_FILE:XCGUI_rebuilt>"
            --backend "${backend}" --suite "${suite}"
            --expected "${CMAKE_CURRENT_SOURCE_DIR}/tests/${expected}"
            --fixtures "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_inputs_fixtures"
            --resource-dll "$<TARGET_FILE:xcgui_image_inputs_resources>"
            --evidence-dir "${CMAKE_CURRENT_BINARY_DIR}/image-adaptive-inputs-${backend}-${suite}")
    endforeach()
endforeach()
add_test(NAME xcgui_image_adaptive_inputs_comparator COMMAND "${XCGUI_VERIFY_PYTHON}" -B -m unittest discover
    -s "${CMAKE_CURRENT_SOURCE_DIR}/tests" -p test_image_adaptive_inputs_oracle.py)

add_executable(xcgui_image_adaptive_inputs_allocation_test tests/image_adaptive_inputs_allocation_test.cpp
    tests/image_native_test.cpp tests/image_inputs_fixtures/exe.rc)
target_include_directories(xcgui_image_adaptive_inputs_allocation_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests" "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_inputs_fixtures")
target_compile_definitions(xcgui_image_adaptive_inputs_allocation_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_image_adaptive_inputs_allocation_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_image_adaptive_inputs_allocation_test PRIVATE xcgui_image_publication_subject
    user32 gdi32 imm32 psapi bcrypt gdiplus windowscodecs ole32)
add_test(NAME xcgui_image_adaptive_inputs_allocation COMMAND xcgui_image_adaptive_inputs_allocation_test)

add_executable(xcgui_image_extract_icon_failure_test tests/image_extract_icon_failure_test.cpp
    tests/image_inputs_native.cpp)
target_include_directories(xcgui_image_extract_icon_failure_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_image_extract_icon_failure_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_image_extract_icon_failure_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_image_extract_icon_failure_test PRIVATE xcgui_image_publication_subject
    user32 gdi32 shell32 gdiplus windowscodecs ole32 psapi bcrypt)
add_test(NAME xcgui_image_extract_icon_failure COMMAND xcgui_image_extract_icon_failure_test
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_extract_icon_fixtures/group-first.ico")

# Repeatable extraction sources: two icon groups and a module without icons.
foreach(kind IN ITEMS groups empty)
    add_library(extract_icon_${kind}_dll SHARED tests/image_extract_icon_fixtures/module.cpp
        tests/image_extract_icon_fixtures/${kind}.rc)
    add_executable(extract_icon_${kind}_exe tests/image_extract_icon_fixtures/module.cpp
        tests/image_extract_icon_fixtures/${kind}.rc)
    target_compile_definitions(extract_icon_${kind}_exe PRIVATE FIXTURE_EXE)
    foreach(role IN ITEMS dll exe)
        set(target extract_icon_${kind}_${role})
        target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
        target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
        target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_extract_icon_fixtures")
    endforeach()
endforeach()

add_executable(xcgui_image_extract_icon_test tests/image_extract_icon_test.cpp tests/image_inputs_native.cpp)
target_include_directories(xcgui_image_extract_icon_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests")
target_compile_definitions(xcgui_image_extract_icon_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_image_extract_icon_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_image_extract_icon_test PRIVATE user32 gdi32 imm32 psapi bcrypt gdiplus windowscodecs ole32)
add_dependencies(xcgui_image_extract_icon_test extract_icon_groups_dll extract_icon_groups_exe
    extract_icon_empty_dll extract_icon_empty_exe)
foreach(backend IN ITEMS gdi wic)
    foreach(suite IN ITEMS contract window clip)
        add_test(NAME xcgui_image_extract_icon_${backend}_${suite} COMMAND "${XCGUI_VERIFY_PYTHON}" -B
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_image_extract_icon.py"
            --probe "$<TARGET_FILE:xcgui_image_extract_icon_test>" --dll "$<TARGET_FILE:XCGUI_rebuilt>"
            --backend "${backend}" --suite "${suite}"
            --expected "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_extract_icon_expected.json"
            --fixtures "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_extract_icon_fixtures"
            --modules "$<TARGET_FILE_DIR:extract_icon_groups_dll>"
            --evidence-dir "${CMAKE_CURRENT_BINARY_DIR}/image-extract-icon-${backend}-${suite}")
    endforeach()
endforeach()
add_test(NAME xcgui_image_extract_icon_comparator COMMAND "${XCGUI_VERIFY_PYTHON}" -B -m unittest discover
    -s "${CMAKE_CURRENT_SOURCE_DIR}/tests" -p test_image_extract_icon_oracle.py)

foreach(role IN ITEMS public_probe test)
    set(target xcgui_image_size_split_${role})
    add_executable(${target} tests/image_size_split_${role}.cpp tests/image_native_test.cpp)
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}/tests")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
    target_link_libraries(${target} PRIVATE user32 gdi32 imm32 psapi bcrypt gdiplus windowscodecs ole32)
endforeach()
target_link_libraries(xcgui_image_size_split_test PRIVATE XCGUI_rebuilt)
foreach(backend IN ITEMS gdi wic)
    foreach(group IN ITEMS state mode0 mode1 mode2 mode3 mode4 mode5)
        add_test(NAME xcgui_image_size_split_${backend}_${group} COMMAND "${XCGUI_VERIFY_PYTHON}" -B
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_image_size_split.py"
            --probe "$<TARGET_FILE:xcgui_image_size_split_public_probe>" --dll "$<TARGET_FILE:XCGUI_rebuilt>"
            --backend "${backend}" --group "${group}"
            --expected "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/image_size_split_expected.json"
            --fixtures "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_size_split_fixtures"
            --evidence-dir "${CMAKE_CURRENT_BINARY_DIR}/size-${backend}-${group}")
    endforeach()
endforeach()
add_test(NAME xcgui_image_size_split_comparator COMMAND "${XCGUI_VERIFY_PYTHON}" -B -m unittest discover
    -s "${CMAKE_CURRENT_SOURCE_DIR}/tests" -p test_image_size_split_oracle.py)

foreach(role IN ITEMS public_probe test)
    set(target xcgui_image_rotation_${role})
    add_executable(${target} tests/image_rotation_${role}.cpp tests/image_native_test.cpp)
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}/tests")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
    target_link_libraries(${target} PRIVATE user32 gdi32 imm32 psapi bcrypt gdiplus windowscodecs ole32)
endforeach()
target_link_libraries(xcgui_image_rotation_test PRIVATE XCGUI_rebuilt)
foreach(backend IN ITEMS gdi wic)
    foreach(suite IN ITEMS state mode0 mode1 mode2 mode3 mode4 mode5)
        add_test(NAME xcgui_image_rotation_${backend}_${suite} COMMAND "${XCGUI_VERIFY_PYTHON}" -B
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_image_rotation.py"
            --probe "$<TARGET_FILE:xcgui_image_rotation_public_probe>" --dll "$<TARGET_FILE:XCGUI_rebuilt>"
            --backend "${backend}" --suite "${suite}"
            --expected "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/image_rotation_expected.json"
            --fixtures "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_rotation_fixtures"
            --evidence-dir "${CMAKE_CURRENT_BINARY_DIR}/rotate-${backend}-${suite}")
    endforeach()
endforeach()
add_test(NAME xcgui_image_rotation_comparator COMMAND "${XCGUI_VERIFY_PYTHON}" -B -m unittest discover
    -s "${CMAKE_CURRENT_SOURCE_DIR}/tests" -p test_image_rotation_oracle.py)
add_executable(xcgui_image_rotation_native_test tests/image_rotation_native_test.cpp src/images/natural_renderer.cpp)
target_include_directories(xcgui_image_rotation_native_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(xcgui_image_rotation_native_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_image_rotation_native_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_image_rotation_native_test PRIVATE user32 gdi32 gdiplus d2d1 d3d11 windowscodecs ole32)
add_test(NAME xcgui_image_rotation_native_test COMMAND xcgui_image_rotation_native_test)

foreach(role IN ITEMS public_probe test)
    set(target xcgui_image_transparent_color_${role})
    add_executable(${target} tests/image_transparent_color_${role}.cpp tests/image_native_test.cpp)
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}/tests")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
    target_link_libraries(${target} PRIVATE user32 gdi32 imm32 psapi bcrypt gdiplus windowscodecs ole32)
endforeach()
target_link_libraries(xcgui_image_transparent_color_test PRIVATE XCGUI_rebuilt)
add_executable(xcgui_image_transparent_color_native_test tests/image_transparent_color_native_test.cpp src/images/natural_renderer.cpp)
target_include_directories(xcgui_image_transparent_color_native_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(xcgui_image_transparent_color_native_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_image_transparent_color_native_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_image_transparent_color_native_test PRIVATE user32 gdi32 gdiplus d2d1 d3d11 windowscodecs ole32)
add_test(NAME xcgui_image_transparent_color_native_test COMMAND xcgui_image_transparent_color_native_test)
foreach(backend IN ITEMS gdi wic)
    foreach(suite IN ITEMS mode0 mode1 mode2 mode3 mode4 mode5)
        add_test(NAME xcgui_image_transparent_color_${backend}_${suite} COMMAND "${XCGUI_VERIFY_PYTHON}" -B
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_image_transparent_color.py"
            --probe "$<TARGET_FILE:xcgui_image_transparent_color_public_probe>" --dll "$<TARGET_FILE:XCGUI_rebuilt>"
            --backend "${backend}" --suite "${suite}"
            --expected "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/image_transparent_color_expected.json"
            --fixtures "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_transparent_color_fixtures"
            --evidence-dir "${CMAKE_CURRENT_BINARY_DIR}/trancolor-${backend}-${suite}")
    endforeach()
endforeach()
add_test(NAME xcgui_image_transparent_color_comparator COMMAND "${XCGUI_VERIFY_PYTHON}" -B -m unittest discover
    -s "${CMAKE_CURRENT_SOURCE_DIR}/tests" -p test_image_transparent_color_oracle.py)

add_executable(xcgui_image_file_inputs_abi_test tests/image_file_inputs_abi_test.cpp)
add_executable(xcgui_image_frame_attach_abi_test tests/image_frame_attach_abi_test.cpp)
target_include_directories(xcgui_image_frame_attach_abi_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_image_frame_attach_abi_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_image_frame_attach_abi_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_image_frame_attach_abi_test PRIVATE XCGUI_rebuilt)
add_test(NAME xcgui_image_frame_attach_abi COMMAND xcgui_image_frame_attach_abi_test)

foreach(role IN ITEMS public_probe linked_probe)
    set(target xcgui_image_frame_attach_${role})
    add_executable(${target} tests/image_frame_attach_public_probe.cpp tests/image_file_inputs_native.cpp)
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
    target_link_libraries(${target} PRIVATE user32 gdi32 imm32 psapi bcrypt gdiplus windowscodecs ole32)
endforeach()
target_compile_definitions(xcgui_image_frame_attach_public_probe PRIVATE "XCGUI_ATTACH_ORIGINAL_PATH=\"${XCGUI_ORIGINAL_DLL_PATH}\"")
target_compile_definitions(xcgui_image_frame_attach_linked_probe PRIVATE IMAGE_FRAME_ATTACH_LINKED)
target_link_libraries(xcgui_image_frame_attach_linked_probe PRIVATE XCGUI_rebuilt)
add_test(NAME xcgui_image_frame_attach_comparator COMMAND "${XCGUI_VERIFY_PYTHON}" -B -m unittest discover
    -s "${CMAKE_CURRENT_SOURCE_DIR}/tests" -p test_image_frame_attach_oracle.py)
execute_process(COMMAND "${XCGUI_VERIFY_PYTHON}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tools/image_frame_attach_inventory.py"
    OUTPUT_VARIABLE image_frame_attach_cases OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
foreach(backend IN ITEMS gdi wic)
    foreach(case IN LISTS image_frame_attach_cases)
        add_test(NAME xcgui_image_frame_attach_${backend}_${case} COMMAND "${XCGUI_VERIFY_PYTHON}" -B
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_image_frame_attach.py"
            --probe "$<TARGET_FILE:xcgui_image_frame_attach_public_probe>" --dll "$<TARGET_FILE:XCGUI_rebuilt>"
            --backend "${backend}" --case "${case}" --role rebuilt
            --expected "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_frame_attach_expected.json"
            --evidence-dir "${CMAKE_CURRENT_BINARY_DIR}/image-frame-attach/${backend}/${case}")
        set_tests_properties(xcgui_image_frame_attach_${backend}_${case} PROPERTIES RUN_SERIAL TRUE)
    endforeach()
endforeach()

target_include_directories(xcgui_image_file_inputs_abi_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_image_file_inputs_abi_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_image_file_inputs_abi_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_image_file_inputs_abi_test PRIVATE XCGUI_rebuilt)
add_test(NAME xcgui_image_file_inputs_abi COMMAND xcgui_image_file_inputs_abi_test)

foreach(role IN ITEMS public_probe linked_probe)
    set(target xcgui_image_file_inputs_${role})
    add_executable(${target} tests/image_file_inputs_public_probe.cpp
        tests/image_file_inputs_render.cpp tests/image_file_inputs_native.cpp)
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
    target_link_libraries(${target} PRIVATE user32 gdi32 imm32 psapi bcrypt gdiplus windowscodecs ole32)
endforeach()
target_compile_definitions(xcgui_image_file_inputs_linked_probe PRIVATE IMAGE_FILE_INPUTS_LINKED)
target_link_libraries(xcgui_image_file_inputs_linked_probe PRIVATE XCGUI_rebuilt)

add_executable(xcgui_temp_file_inputs_test tests/temp_file_inputs_test.cpp)
target_include_directories(xcgui_temp_file_inputs_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_temp_file_inputs_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_temp_file_inputs_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_temp_file_inputs_test PRIVATE XCGUI_rebuilt psapi bcrypt)
add_test(NAME xcgui_temp_file_inputs COMMAND xcgui_temp_file_inputs_test "${CMAKE_CURRENT_BINARY_DIR}/temp-file-inputs")

add_executable(xcgui_image_file_inputs_failure_test tests/image_file_inputs_failure_test.cpp tests/image_file_inputs_native.cpp)
target_include_directories(xcgui_image_file_inputs_failure_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_image_file_inputs_failure_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_image_file_inputs_failure_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_image_file_inputs_failure_test PRIVATE xcgui_image_publication_subject gdiplus windowscodecs ole32 psapi bcrypt)

# Private font inputs use a local, uninstalled witness. Generation parses SFNT
# bytes only; configuring/building these targets never loads a font or an oracle.
set(FONT_PRIVATE_FIXTURES "${CMAKE_CURRENT_BINARY_DIR}/font-private-fixtures")
set(XCGUI_FONT_PRIVATE_OUTPUT_ROOT "${CMAKE_CURRENT_BINARY_DIR}" CACHE PATH
    "Allowed output root for isolated private font probes")
execute_process(COMMAND "${XCGUI_VERIFY_PYTHON}" -Xutf8 -B
    "${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_private_font_fixtures.py"
    --output "${FONT_PRIVATE_FIXTURES}"
    RESULT_VARIABLE font_fixture_result OUTPUT_VARIABLE font_fixture_output ERROR_VARIABLE font_fixture_error)
if(NOT font_fixture_result EQUAL 0)
    message(FATAL_ERROR "Local private font fixture generation failed: ${font_fixture_error}")
endif()
configure_file(tests/font_private_fixture.rc.in "${CMAKE_CURRENT_BINARY_DIR}/font_private_fixture.rc" @ONLY)
add_library(xcgui_font_private_resources SHARED tests/font_private_fixture_module.cpp
    "${CMAKE_CURRENT_BINARY_DIR}/font_private_fixture.rc")
set(FONT_FORMAT_FIXTURES "${CMAKE_CURRENT_BINARY_DIR}/font-format-fixtures")
execute_process(COMMAND "${XCGUI_VERIFY_PYTHON}" -Xutf8 -B
    "${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_private_font_formats.py"
    --witness "${FONT_PRIVATE_FIXTURES}/private-witness.ttf" --output "${FONT_FORMAT_FIXTURES}"
    COMMAND_ERROR_IS_FATAL ANY OUTPUT_QUIET)
foreach(role IN ITEMS dynamic original)
    add_executable(xcgui_font_format_${role}_probe tests/font_private_format_probe.cpp "${FONT_FORMAT_FIXTURES}/fixture.rc")
    target_include_directories(xcgui_font_format_${role}_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_definitions(xcgui_font_format_${role}_probe PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_options(xcgui_font_format_${role}_probe PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
    target_link_libraries(xcgui_font_format_${role}_probe PRIVATE psapi bcrypt gdiplus)
endforeach()
target_compile_definitions(xcgui_font_format_original_probe PRIVATE XCGUI_ORIGINAL_ORACLE)
set_target_properties(xcgui_font_format_dynamic_probe PROPERTIES OUTPUT_NAME fft)
set_target_properties(xcgui_font_format_original_probe PROPERTIES OUTPUT_NAME ffo)
foreach(backend IN ITEMS gdi dwrite)
    add_test(NAME xcgui_font_format_${backend} COMMAND xcgui_font_format_dynamic_probe
        "$<TARGET_FILE:XCGUI_rebuilt>" "${FONT_FORMAT_FIXTURES}" ${backend} valid)
    add_test(NAME xcgui_font_cache_${backend} COMMAND xcgui_font_format_dynamic_probe
        "$<TARGET_FILE:XCGUI_rebuilt>" "${FONT_FORMAT_FIXTURES}" ${backend} cache)
    set_tests_properties(xcgui_font_format_${backend} xcgui_font_cache_${backend} PROPERTIES RUN_SERIAL TRUE TIMEOUT 60)
endforeach()
foreach(role IN ITEMS dynamic original linked)
    set(target xcgui_font_private_${role}_probe)
    add_executable(${target} tests/font_private_inputs_probe.cpp "${CMAKE_CURRENT_BINARY_DIR}/font_private_fixture.rc")
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
        FONT_PRIVATE_TASK_ROOT="${XCGUI_FONT_PRIVATE_OUTPUT_ROOT}")
    target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
    target_link_libraries(${target} PRIVATE user32 gdi32 gdiplus psapi bcrypt)
endforeach()
set_target_properties(xcgui_font_private_dynamic_probe PROPERTIES OUTPUT_NAME fpd)
set_target_properties(xcgui_font_private_original_probe PROPERTIES OUTPUT_NAME fpo)
set_target_properties(xcgui_font_private_linked_probe PROPERTIES OUTPUT_NAME fpl)
foreach(role IN ITEMS dynamic original)
    add_executable(xcgui_font_clone_${role}_probe tests/font_clone_gate_probe.cpp)
    target_include_directories(xcgui_font_clone_${role}_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_definitions(xcgui_font_clone_${role}_probe PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_options(xcgui_font_clone_${role}_probe PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
    target_link_libraries(xcgui_font_clone_${role}_probe PRIVATE user32 gdi32 gdiplus psapi bcrypt)
endforeach()
set_target_properties(xcgui_font_clone_dynamic_probe PROPERTIES OUTPUT_NAME fgd)
set_target_properties(xcgui_font_clone_original_probe PROPERTIES OUTPUT_NAME fgo)
target_compile_definitions(xcgui_font_clone_original_probe PRIVATE XCGUI_ORIGINAL_ORACLE)
add_executable(xcgui_font_core_unload_test tests/font_core_unload_test.cpp)
target_include_directories(xcgui_font_core_unload_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_font_core_unload_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_font_core_unload_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_font_core_unload_test PRIVATE user32 gdi32 psapi bcrypt)
set_target_properties(xcgui_font_core_unload_test PROPERTIES OUTPUT_NAME fcu)
foreach(order IN ITEMS font-first core-first)
    foreach(cleanup IN ITEMS clean live)
        add_test(NAME xcgui_font_core_${order}_${cleanup} COMMAND xcgui_font_core_unload_test
            "$<TARGET_FILE:XCGUI_rebuilt>" "${FONT_PRIVATE_FIXTURES}/private-witness.ttf" ${order} ${cleanup})
        set_tests_properties(xcgui_font_core_${order}_${cleanup} PROPERTIES RUN_SERIAL TRUE TIMEOUT 60)
    endforeach()
endforeach()
foreach(mode IN ITEMS ready gdi dwrite)
    add_test(NAME xcgui_font_clone_${mode} COMMAND xcgui_font_clone_dynamic_probe "$<TARGET_FILE:XCGUI_rebuilt>" ${mode})
    set_tests_properties(xcgui_font_clone_${mode} PROPERTIES RUN_SERIAL TRUE TIMEOUT 60)
endforeach()
target_compile_definitions(xcgui_font_private_original_probe PRIVATE XCGUI_ORIGINAL_ORACLE)
target_compile_definitions(xcgui_font_private_linked_probe PRIVATE FONT_PRIVATE_LINKED)
target_link_libraries(xcgui_font_private_linked_probe PRIVATE XCGUI_rebuilt)
add_executable(xcgui_font_private_collection_lifetime tests/font_private_collection_lifetime.cpp)
target_compile_definitions(xcgui_font_private_collection_lifetime PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_font_private_collection_lifetime PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_font_private_collection_lifetime PRIVATE user32 gdi32)
set_target_properties(xcgui_font_private_collection_lifetime PROPERTIES OUTPUT_NAME fpc)
add_executable(xcgui_font_private_abi_test tests/font_private_inputs_abi_test.cpp)
target_include_directories(xcgui_font_private_abi_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_font_private_abi_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_font_private_abi_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_font_private_abi_test PRIVATE XCGUI_rebuilt)
set_target_properties(xcgui_font_private_abi_test PROPERTIES OUTPUT_NAME fpa)
add_test(NAME xcgui_font_private_abi COMMAND xcgui_font_private_abi_test)
add_test(NAME xcgui_font_private_comparator COMMAND "${XCGUI_VERIFY_PYTHON}" -Xutf8 -B
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_private_font_comparator.py")
add_executable(xcgui_font_private_failure_test tests/font_private_inputs_failure_test.cpp
    "${CMAKE_CURRENT_BINARY_DIR}/font_private_fixture.rc")
target_include_directories(xcgui_font_private_failure_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(xcgui_font_private_failure_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_font_private_failure_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
target_link_libraries(xcgui_font_private_failure_test PRIVATE xcgui_image_publication_subject user32 gdi32 psapi bcrypt)
set_target_properties(xcgui_font_private_failure_test PROPERTIES OUTPUT_NAME fpf)
add_executable(xcgui_font_private_dwrite_failure_test tests/font_private_dwrite_failure_test.cpp src/font_private_dwrite.cpp)
target_compile_definitions(xcgui_font_private_dwrite_failure_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(xcgui_font_private_dwrite_failure_test PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
set_target_properties(xcgui_font_private_dwrite_failure_test PROPERTIES OUTPUT_NAME fpw)

# Native tests remain behind the parent's execution handoff. Keep suite names in
# CTest/receipts and use font/backend/index paths for Windows process creation.
add_test(NAME xcgui_font_private_fixture COMMAND "${XCGUI_VERIFY_PYTHON}" -Xutf8 -B
    "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_private_font_fixture.py"
    --fixtures "${FONT_PRIVATE_FIXTURES}" --receipt "${CMAKE_CURRENT_BINARY_DIR}/font/fixture.json")
add_test(NAME xcgui_font_private_paths COMMAND "${XCGUI_VERIFY_PYTHON}" -Xutf8 -B
    "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_private_font_paths.py"
    --project-root "${CMAKE_CURRENT_SOURCE_DIR}" --session "${CMAKE_CURRENT_BINARY_DIR}"
    --build "${CMAKE_CURRENT_BINARY_DIR}" --receipt "${CMAKE_CURRENT_BINARY_DIR}/font/paths.json")
add_test(NAME xcgui_font_private_collection COMMAND "${XCGUI_VERIFY_PYTHON}" -Xutf8 -B
    "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_private_font_collection.py"
    --probe "$<TARGET_FILE:xcgui_font_private_collection_lifetime>"
    --font "${FONT_PRIVATE_FIXTURES}/private-witness.ttf" --evidence-dir "${CMAKE_CURRENT_BINARY_DIR}/font/0")
set_tests_properties(xcgui_font_private_collection PROPERTIES RUN_SERIAL TRUE TIMEOUT 600
    FIXTURES_SETUP font_private_system)
foreach(suite IN ITEMS contract scenes)
    if(suite STREQUAL "contract")
        set(font_suite_index 1)
    else()
        set(font_suite_index 2)
    endif()
    add_test(NAME xcgui_font_private_${suite} COMMAND "${XCGUI_VERIFY_PYTHON}" -Xutf8 -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_private_font_${suite}.py"
        --reference-module "${XCGUI_ORIGINAL_DLL_PATH}"
        --original-probe "$<TARGET_FILE:xcgui_font_private_original_probe>"
        --candidate-probe "$<TARGET_FILE:xcgui_font_private_dynamic_probe>"
        --candidate-dll "$<TARGET_FILE:XCGUI_rebuilt>" --fixtures "${FONT_PRIVATE_FIXTURES}"
        --resource-module "$<TARGET_FILE:xcgui_font_private_resources>"
        --evidence-dir "${CMAKE_CURRENT_BINARY_DIR}/font/${font_suite_index}")
    set_tests_properties(xcgui_font_private_${suite} PROPERTIES RUN_SERIAL TRUE TIMEOUT 1200
        FIXTURES_REQUIRED font_private_system)
endforeach()

# The public build exercises its own package. Live comparisons require a
# separately supplied input; it is never looked up relative to the checkout.
get_property(registered_tests DIRECTORY PROPERTY TESTS)
foreach(test_name IN LISTS registered_tests)
    if(test_name MATCHES "_original_probe$" OR test_name MATCHES "^xcgui_(adapter_data_oracle|font_private_contract|font_private_scenes)$")
        if(XCGUI_ORIGINAL_DLL_PATH)
            set_property(TEST ${test_name} APPEND PROPERTY ENVIRONMENT "XCGUI_REFERENCE_SHA256=${XCGUI_REFERENCE_SHA256}")
        else()
            set_tests_properties(${test_name} PROPERTIES DISABLED TRUE)
        endif()
    endif()
endforeach()
foreach(backend IN ITEMS gdi dwrite)
    if(backend STREQUAL "gdi")
        set(font_backend_dir g)
    else()
        set(font_backend_dir d)
    endif()
    add_test(NAME xcgui_font_private_failure_${backend} COMMAND "${XCGUI_VERIFY_PYTHON}" -Xutf8 -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_private_font_failure.py"
        --probe "$<TARGET_FILE:xcgui_font_private_failure_test>" --fixtures "${FONT_PRIVATE_FIXTURES}"
        --evidence-dir "${CMAKE_CURRENT_BINARY_DIR}/font/5/${font_backend_dir}" --backend "${backend}")
    set_tests_properties(xcgui_font_private_failure_${backend} PROPERTIES RUN_SERIAL TRUE TIMEOUT 300
        FIXTURES_REQUIRED font_private_system)
endforeach()
add_test(NAME xcgui_font_private_dwrite_failure COMMAND xcgui_font_private_dwrite_failure_test
    "${FONT_PRIVATE_FIXTURES}/private-witness.ttf")
set_tests_properties(xcgui_font_private_dwrite_failure PROPERTIES RUN_SERIAL TRUE TIMEOUT 120
    FIXTURES_REQUIRED font_private_system)
add_test(NAME xcgui_image_file_inputs_failure COMMAND xcgui_image_file_inputs_failure_test
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_file_inputs_fixtures" "${CMAKE_CURRENT_BINARY_DIR}/file-inputs-failure")
add_test(NAME xcgui_image_file_inputs_comparator COMMAND "${XCGUI_VERIFY_PYTHON}" -B -m unittest discover
    -s "${CMAKE_CURRENT_SOURCE_DIR}/tests" -p test_image_file_inputs_oracle.py)

execute_process(COMMAND "${XCGUI_VERIFY_PYTHON}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tools/image_file_inputs_inventory.py"
    OUTPUT_VARIABLE image_file_input_suites OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
foreach(backend IN ITEMS gdi wic)
    foreach(suite IN LISTS image_file_input_suites)
        # Keep copied probe paths short for Windows process creation in deep build roots.
        list(FIND image_file_input_suites "${suite}" image_file_input_suite_index)
        add_test(NAME xcgui_image_file_inputs_${backend}_${suite} COMMAND "${XCGUI_VERIFY_PYTHON}" -B
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_image_file_inputs.py" run
            --probe "$<TARGET_FILE:xcgui_image_file_inputs_public_probe>" --dll "$<TARGET_FILE:XCGUI_rebuilt>"
            --backend "${backend}" --suite "${suite}" --role rebuilt
            --expected "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_file_inputs_expected.json"
            --fixtures "${CMAKE_CURRENT_SOURCE_DIR}/tests/image_file_inputs_fixtures"
            --evidence-dir "${CMAKE_CURRENT_BINARY_DIR}/file/${backend}/${image_file_input_suite_index}" --fresh-run)
        set_tests_properties(xcgui_image_file_inputs_${backend}_${suite} PROPERTIES RUN_SERIAL TRUE)
    endforeach()
endforeach()

# Reference consumers share the configured input path.
foreach(target IN ITEMS
    xcgui_anima_state_original_probe
    xcgui_utility_original_probe
    xcgui_factory_original_probe
    xcgui_debug_original_probe
    xcgui_draw_original_probe
    xcgui_draw_gdi_original_probe
    xcgui_ease_original_probe
    xcgui_font_clone_original_probe
    xcgui_font_format_original_probe
    xcgui_font_private_original_probe
    xcgui_font_sources_original_probe
    xcgui_font_original_probe
    xcgui_init_original_probe
    xcgui_loader_path_original_probe
    xcgui_object_model_original_probe
    xcgui_text_measure_original_probe
    xcgui_window_original_probe
)
    target_compile_definitions(${target} PRIVATE "XCGUI_ORIGINAL_DLL_PATH=L\"${XCGUI_ORIGINAL_DLL_PATH}\"")
endforeach()
