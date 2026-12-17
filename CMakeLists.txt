cmake_minimum_required(VERSION 3.13)
project(PacManVsTest C CXX)   # CXX: SDL2's Wii U software keyboard is C++, so link with the C++ linker
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
if(NOT WUT AND NOT WUT_ROOT)
message(FATAL_ERROR "WUT is not set. Configure with the wut toolchain, e.g.: cmake -B build -DCMAKE_TOOLCHAIN_FILE=$DEVKITPRO/wut/share/wut.toolchain.cmake")
endif()
set(SOURCES main.c)
add_executable(PacManVsTest ${SOURCES})
set_target_properties(PacManVsTest PROPERTIES OUTPUT_NAME "PacManVsTest" LINKER_LANGUAGE CXX)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(SDL2_SHARED OFF CACHE BOOL "" FORCE)
set(SDL2_image_SHARED OFF CACHE BOOL "" FORCE)
find_package(SDL2 CONFIG QUIET)
if(SDL2_FOUND)
if(TARGET SDL2::SDL2-static)
set(SDL2_TARGET SDL2::SDL2-static)
elseif(TARGET SDL2::SDL2)
set(SDL2_TARGET SDL2::SDL2)
else()
set(SDL2_TARGET "")
endif()
else()
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
set(SDL2_TARGET PkgConfig::SDL2)
endif()
find_library(SDL2_IMAGE_LIB NAMES SDL2_image PATHS "$ENV{DEVKITPRO}/portlibs/wiiu/lib" NO_DEFAULT_PATH)
find_path(SDL2_IMAGE_INC NAMES SDL_image.h PATHS "$ENV{DEVKITPRO}/portlibs/wiiu/include/SDL2" NO_DEFAULT_PATH)
if(NOT SDL2_IMAGE_LIB)
message(FATAL_ERROR "SDL2_image not found. Install wiiu-sdl2_image via dkp-pacman: dkp-pacman -S wiiu-sdl2_image")
endif()
# ---- in-game updater: needs libcurl (+ mbedtls for https). Install with: dkp-pacman -S wiiu-curl wiiu-mbedtls wiiu-zlib
find_library(CURL_LIB NAMES curl PATHS "$ENV{DEVKITPRO}/portlibs/wiiu/lib" NO_DEFAULT_PATH)
find_path(CURL_INC NAMES curl/curl.h PATHS "$ENV{DEVKITPRO}/portlibs/wiiu/include" NO_DEFAULT_PATH)
set(UPDATER_LIBS "")
if(CURL_LIB AND CURL_INC)
    foreach(lib mbedtls mbedx509 mbedcrypto nghttp2 brotlidec brotlicommon zstd z)   # curl's own dependencies; order matters for static linking, missing ones are skipped
        find_library(UPD_${lib} NAMES ${lib} PATHS "$ENV{DEVKITPRO}/portlibs/wiiu/lib" "$ENV{DEVKITPRO}/portlibs/ppc/lib" NO_DEFAULT_PATH)
        if(UPD_${lib})
            list(APPEND UPDATER_LIBS ${UPD_${lib}})
        endif()
    endforeach()
    target_include_directories(PacManVsTest PRIVATE ${CURL_INC})
    target_compile_definitions(PacManVsTest PRIVATE HAVE_CURL)
    set(UPDATER_LIBS ${CURL_LIB} ${UPDATER_LIBS})
    message(STATUS "Updater: libcurl found, in-game updater enabled")
else()
    message(WARNING "libcurl not found: building WITHOUT the in-game updater. Install it: dkp-pacman -S wiiu-curl wiiu-mbedtls wiiu-zlib")
endif()
target_link_libraries(PacManVsTest PRIVATE ${SDL2_TARGET} ${SDL2_IMAGE_LIB} ${UPDATER_LIBS} webp m)
target_compile_options(PacManVsTest PRIVATE -O2 -Wall -Wextra -Wno-unused-parameter -ffunction-sections -fdata-sections)
target_include_directories(PacManVsTest PRIVATE ${SDL2_IMAGE_INC})
target_compile_definitions(PacManVsTest PRIVATE SDL_MAIN_HANDLED)
wut_create_rpx(PacManVsTest)
set(ASSET_FILES
title_sheet.png
players_select_sheet.png
gamepad_select_sheet.png
game_sprites.png
game2_sprites.png
ui_sheet.png
results_sheet.png
font_sheet.png
contact_sheet.png
numbers.png
accesory.png
quickplay.png
controllers.png
coin_credit.wav
rallyx_start.wav
rallyx_crash.wav
digdugintro.wav
digdugdie.wav
galagaintro.wav
galagadie.wav
space.wav
3dview.png
intro_music.wav
intro_music2.wav
intro_music3.wav
chomp.wav
eat_ghost.wav
death.wav
power.wav
fruit_spawn.wav
voice_fruit.wav
voice_power.wav
gulp.wav
gulp_voice.wav
menu_select.wav
menu_scroll.wav
menu_back.wav
siren.wav
ending.wav
pass.wav
intro.wav
32.wav
31.wav
excellent_red.wav
excellent_cyan.wav
excellent_pink.wav
excellent_green.wav
music_panic_pier.wav
music_frantic_forest.wav
music_rip_park.wav
music_manic_manor.wav
music_haunted_hall.wav
gogogo.wav
you_can_do_it.wav
500ptsleft.wav
1kptsleft.wav
10dotsleft.wav
itslookingnotsogood.wav
pacmanatethefruit.wav
congratulations.wav
red_champion.wav
blue_champion.wav
pink_champion.wav
green_champion.wav
redgotafruit.wav
bluegotafruit.wav
pinkgotafruit.wav
greengotafruit.wav
ohno1.wav
ohno2.wav
ohno3.wav
)
add_custom_target(stage_assets ALL
COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/stage"
COMMAND ${CMAKE_COMMAND} -E copy_if_different ${ASSET_FILES} "${CMAKE_BINARY_DIR}/stage"
WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
COMMENT "Staging assets into ${CMAKE_BINARY_DIR}/stage"
VERBATIM
)
add_custom_target(stage_rpx ALL
COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/stage"
COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_BINARY_DIR}/PacManVsTest.rpx" "${CMAKE_BINARY_DIR}/stage"
DEPENDS "${CMAKE_BINARY_DIR}/PacManVsTest.rpx"
COMMENT "Copying PacManVsTest.rpx into ${CMAKE_BINARY_DIR}/stage"
VERBATIM
)
# ---- WUHB: one file with the game and all its assets (saves are NOT in it) ----
set(CONTENT_DIR "${CMAKE_BINARY_DIR}/content")
file(REMOVE_RECURSE "${CONTENT_DIR}")
file(MAKE_DIRECTORY "${CONTENT_DIR}")
foreach(f ${ASSET_FILES})
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/${f}" "${CONTENT_DIR}/${f}" COPYONLY)
endforeach()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/cacert.pem")   # optional: CA bundle so the updater can fully verify https (curl.se/ca/cacert.pem)
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/cacert.pem" "${CONTENT_DIR}/cacert.pem" COPYONLY)
endif()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/spawn.wav")   # optional sound the code asks for
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/spawn.wav" "${CONTENT_DIR}/spawn.wav" COPYONLY)
endif()

# Home Menu art: icon.png 128x128, tv.png 1280x720, drc.png 854x480 (next to this file)
set(WUHB_ART "")
foreach(pair "ICON;icon.png" "TVSPLASH;tv.png" "DRCSPLASH;drc.png")
    list(GET pair 0 key)
    list(GET pair 1 file)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${file}")
        list(APPEND WUHB_ART ${key} "${CMAKE_CURRENT_SOURCE_DIR}/${file}")
    else()
        message(WARNING "${file} not found: building the .wuhb without it")
    endif()
endforeach()

wut_create_wuhb(PacManVsTest
    CONTENT "${CONTENT_DIR}"
    NAME "Pac-Man Vs."
    SHORTNAME "Pac-Man Vs."
    AUTHOR "blueshellmods"
    ${WUHB_ART})
