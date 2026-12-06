cmake_minimum_required(VERSION 3.16)
project(KamusHashCpp VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Temukan paket SDL2.
find_package(SDL2 REQUIRED)

# ---------------------------------------------------------------------------
# Windows / MSYS2: salin DLL runtime ke folder executable.
#
# Tanpa langkah ini, Windows bisa memuat SDL2.dll lama dari C:\Windows\System32
# (folder System32 selalu dicek sebelum PATH) sehingga muncul error:
#   0xc0000139 STATUS_ENTRYPOINT_NOT_FOUND
# Folder executable dicek paling awal, jadi menyalin DLL yang benar ke sana
# membuat aplikasi/test memakai versi yang cocok dengan compiler.
# ---------------------------------------------------------------------------
if(MINGW)
    get_filename_component(KAMUS_COMPILER_BIN "${CMAKE_CXX_COMPILER}" DIRECTORY)
    find_file(KAMUS_SDL2_DLL
        NAMES SDL2.dll
        HINTS "${KAMUS_COMPILER_BIN}" "${SDL2_DIR}/../../bin"
    )

    set(KAMUS_RUNTIME_DLLS "")
    if(KAMUS_SDL2_DLL)
        list(APPEND KAMUS_RUNTIME_DLLS "${KAMUS_SDL2_DLL}")
    endif()
    foreach(KAMUS_DLL_NAME
            libstdc++-6.dll
            libgcc_s_seh-1.dll
            libwinpthread-1.dll)
        if(EXISTS "${KAMUS_COMPILER_BIN}/${KAMUS_DLL_NAME}")
            list(APPEND KAMUS_RUNTIME_DLLS
                "${KAMUS_COMPILER_BIN}/${KAMUS_DLL_NAME}")
        endif()
    endforeach()

    function(kamus_copy_runtime_dlls target)
        if(KAMUS_RUNTIME_DLLS)
            add_custom_command(TARGET ${target} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    ${KAMUS_RUNTIME_DLLS}
                    $<TARGET_FILE_DIR:${target}>
                COMMENT "Copying runtime DLLs for ${target}"
            )
        endif()
    endfunction()
endif()

include_directories(
    include
    libs
    libs/imgui
    ${SDL2_INCLUDE_DIRS}
)

# Sumber struktur data Hashmap, kamus, Easter Egg, dan UI.
set(CORE_SOURCES
    src/TextUtil.cpp
    src/HashDictionary.cpp
    src/DictionaryData.cpp
    src/AppUI.cpp
)

set(IMGUI_SOURCES
    libs/imgui/imgui.cpp
    libs/imgui/imgui_draw.cpp
    libs/imgui/imgui_tables.cpp
    libs/imgui/imgui_widgets.cpp
)

set(IMGUI_BACKEND_SOURCES
    libs/imgui/imgui_impl_sdl2.cpp
    libs/imgui/imgui_impl_sdlrenderer2.cpp
)

set(SOURCES
    src/main.cpp
    ${CORE_SOURCES}
    ${IMGUI_SOURCES}
    ${IMGUI_BACKEND_SOURCES}
)

# Aplikasi utama: Kamus Hash (Hashmap sesuai materi).
add_executable(kamus_app ${SOURCES})

target_link_libraries(kamus_app PRIVATE
    ${SDL2_LIBRARIES}
    ${CMAKE_DL_LIBS}
)
if(COMMAND kamus_copy_runtime_dlls)
    kamus_copy_runtime_dlls(kamus_app)
endif()

# Test harness mandiri untuk Hashmap, HashDictionary, dan EasterEgg.
add_executable(kamus_tests
    tests/test_hashmap.cpp
    ${CORE_SOURCES}
    ${IMGUI_SOURCES}
)
target_link_libraries(kamus_tests PRIVATE
    ${SDL2_LIBRARIES}
    ${CMAKE_DL_LIBS}
)
if(COMMAND kamus_copy_runtime_dlls)
    kamus_copy_runtime_dlls(kamus_tests)
endif()

enable_testing()
add_test(NAME hashmap_tests
    COMMAND kamus_tests ${CMAKE_CURRENT_SOURCE_DIR}/data/dictionary.csv
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)

# Salin folder data dan assets ke direktori build otomatis.
add_custom_command(TARGET kamus_app POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/data
        $<TARGET_FILE_DIR:kamus_app>/data
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:kamus_app>/assets
)
