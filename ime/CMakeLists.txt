# libime.a
set(LIBIME_SOURCES
    cand_info.cpp
    comp_str.cpp
    config.cpp
    convert.cpp
    debug.cpp
    imm.cpp
    immsec.cpp
    input.cpp
    langbar.cpp
    langbar_imm.cpp
    keychar.cpp
    main.cpp
    postal.cpp
    process.cpp
    regword.cpp
    ui.cpp
    uicand.cpp
    uicomp.cpp
    uiguide.cpp
    uistate.cpp
    vksub.cpp)

# Link objects directly into the IME so exports are not omitted by archive extraction.
add_library(libime_objects OBJECT ${LIBIME_SOURCES})
target_include_directories(libime_objects PRIVATE ${CMAKE_SOURCE_DIR})

add_library(libime STATIC $<TARGET_OBJECTS:libime_objects>)
set_target_properties(libime PROPERTIES PREFIX "")

# mzimeja.ime
add_library(ime SHARED mzimeja.def $<TARGET_OBJECTS:libime_objects>)
add_project_resource(ime mzimeja_res.rc utf8)
target_link_libraries(ime kernel32 user32 gdi32 advapi32 comctl32 imm32 shlwapi ole32 oleaut32 uuid)

target_compile_options(ime PRIVATE -DIME_DLL=1)
set_source_files_properties(langbar.cpp PROPERTIES
    COMPILE_DEFINITIONS "WINVER=0x0501;_WIN32_WINNT=0x0501")
set_target_properties(ime PROPERTIES PREFIX "")
set_target_properties(ime PROPERTIES SUFFIX "")
set_target_properties(ime PROPERTIES OUTPUT_NAME "mzimeja.ime")

# imetests.exe
add_executable(imetests tests.cpp)
add_project_resource(imetests mzimeja_res.rc utf8)
target_link_libraries(imetests libime kernel32 user32 gdi32 advapi32 comctl32 imm32 shlwapi)
target_link_libraries(libime PUBLIC ole32 oleaut32 uuid)

add_executable(ime_load_test ../test/ime_load_test.cpp)
target_link_libraries(ime_load_test libime kernel32 user32 gdi32 advapi32 comctl32 imm32 shlwapi)
add_dependencies(ime_load_test ime)

add_executable(langbar_activation_test ../test/langbar_activation_test.cpp)
target_link_libraries(langbar_activation_test ole32 uuid)
add_dependencies(langbar_activation_test ime)

add_executable(langbar_imm_test ../test/langbar_imm_test.cpp)
target_link_libraries(langbar_imm_test libime kernel32 user32 gdi32 advapi32 comctl32 imm32 shlwapi)

add_executable(candidate_window_test ../test/candidate_window_test.cpp)
target_link_libraries(candidate_window_test libime kernel32 user32 gdi32 advapi32 comctl32 imm32 shlwapi)

# do statically link
set_target_properties(ime PROPERTIES LINK_DEPENDS_NO_SHARED 1)
set_target_properties(ime PROPERTIES LINK_SEARCH_START_STATIC 1)
set_target_properties(ime PROPERTIES LINK_SEARCH_END_STATIC 1)
