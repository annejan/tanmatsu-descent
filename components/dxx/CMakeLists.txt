# DXX-Rebirth (Descent 1) as an ESP-IDF component.
#
# The engine sources come from the rebirth/ submodule. Upstream builds with
# SCons and a configure step; this file lists the sources that a native
# "d1x=1 opengl=0 sdl2=0" build compiles, and port/dxxsconf.h stands in for
# the configure result. Rebirth's software renderer only exists on SDL 1.2:
# shim/ has the SDL 1.2 headers (from sdl12-compat) and port/ implements the
# part of SDL 1.2 that the engine uses on top of the badge.

set(R ${CMAKE_CURRENT_LIST_DIR}/rebirth)
set(GEN ${CMAKE_CURRENT_BINARY_DIR}/generated)

if(NOT EXISTS ${R}/SConstruct)
    message(FATAL_ERROR "DXX-Rebirth is missing. Run: git submodule update --init")
endif()

set(common_srcs
    common/2d/2dsline.cpp
    common/2d/bitblt.cpp
    common/2d/bitmap.cpp
    common/2d/box.cpp
    common/2d/canvas.cpp
    common/2d/circle.cpp
    common/2d/disc.cpp
    common/2d/font.cpp
    common/2d/gpixel.cpp
    common/2d/line.cpp
    common/2d/palette.cpp
    common/2d/pixel.cpp
    common/2d/rect.cpp
    common/2d/rle.cpp
    common/2d/scalec.cpp
    common/3d/clipper.cpp
    common/3d/draw.cpp
    common/3d/globvars.cpp
    common/3d/instance.cpp
    common/3d/matrix.cpp
    common/3d/points.cpp
    common/3d/rod.cpp
    common/3d/setup.cpp
    common/arch/sdl/joy.cpp
    common/arch/sdl/key.cpp
    common/arch/sdl/mouse.cpp
    common/arch/sdl/timer.cpp
    common/arch/sdl/window.cpp
    common/main/cglobal.cpp
    common/main/cli.cpp
    common/main/cmd.cpp
    common/main/cvar.cpp
    common/main/icasemap.cpp
    common/main/piggy.cpp
    common/maths/fixc.cpp
    common/maths/homing.cpp
    common/maths/rand.cpp
    common/maths/tables.cpp
    common/maths/vecmat.cpp
    common/mem/mem.cpp
    common/misc/error.cpp
    common/misc/hmp.cpp
    common/misc/ignorecase.cpp
    common/misc/physfsrwops.cpp
    common/misc/physfsx.cpp
    common/misc/strutil.cpp
    common/misc/vgrphys.cpp
    common/misc/vgwphys.cpp
    common/texmap/ntmap.cpp
    common/texmap/scanline.cpp
    common/texmap/tmapflat.cpp
)

set(d1x_srcs
    d1x-rebirth/main/custom.cpp
    d1x-rebirth/main/movie.cpp
    d1x-rebirth/main/snddecom.cpp
    d2x-rebirth/libmve/decoder16.cpp
    d2x-rebirth/libmve/decoder8.cpp
    d2x-rebirth/libmve/mve_audio.cpp
    d2x-rebirth/libmve/mvelib.cpp
    d2x-rebirth/libmve/mveplay.cpp
    similar/2d/palette.cpp
    similar/2d/pcx.cpp
    similar/3d/interp.cpp
    similar/arch/sdl/digi.cpp
    similar/arch/sdl/digi_audio.cpp
    similar/arch/sdl/init.cpp
    similar/main/ai.cpp
    similar/main/aipath.cpp
    similar/main/automap.cpp
    similar/main/bm.cpp
    similar/main/bmread.cpp
    similar/main/cntrlcen.cpp
    similar/main/collide.cpp
    similar/main/console.cpp
    similar/main/controls.cpp
    similar/main/credits.cpp
    similar/main/digiobj.cpp
    similar/main/effects.cpp
    similar/main/endlevel.cpp
    similar/main/fireball.cpp
    similar/main/fuelcen.cpp
    similar/main/fvi.cpp
    similar/main/gamecntl.cpp
    similar/main/gamefont.cpp
    similar/main/gamemine.cpp
    similar/main/gamerend.cpp
    similar/main/gamesave.cpp
    similar/main/gameseg.cpp
    similar/main/gameseq.cpp
    similar/main/gauges.cpp
    similar/main/hostage.cpp
    similar/main/hud.cpp
    similar/main/iff.cpp
    similar/main/inferno.cpp
    similar/main/kmatrix.cpp
    similar/main/laser.cpp
    similar/main/lighting.cpp
    similar/main/mglobal.cpp
    similar/main/mission.cpp
    similar/main/morph.cpp
    similar/main/multi.cpp
    similar/main/multibot.cpp
    similar/main/net_udp.cpp
    similar/main/newdemo.cpp
    similar/main/object.cpp
    similar/main/paging.cpp
    similar/main/physics.cpp
    similar/main/piggy.cpp
    similar/main/player.cpp
    similar/main/polyobj.cpp
    similar/main/powerup.cpp
    similar/main/render.cpp
    similar/main/robot.cpp
    similar/main/scores.cpp
    similar/main/segment.cpp
    similar/main/slew.cpp
    similar/main/switch.cpp
    similar/main/terrain.cpp
    similar/main/texmerge.cpp
    similar/main/text.cpp
    similar/main/vclip.cpp
    similar/main/vers_id.cpp
    similar/main/wall.cpp
    similar/main/weapon.cpp
    similar/misc/args.cpp
    similar/misc/physfsx.cpp
)

set(engine_srcs "")
foreach(f ${common_srcs} ${d1x_srcs})
    list(APPEND engine_srcs ${R}/${f})
endforeach()

# Build a patched copy of the upstream source file ${rel}. The other
# arguments are pairs of text to find and text to put in its place. If
# upstream changes and a text is not found, the configure step stops.
function(dxx_patched_copy rel)
    file(READ ${R}/${rel} text)
    set(pairs ${ARGN})
    list(LENGTH pairs n)
    math(EXPR last "${n} - 1")
    foreach(i RANGE 0 ${last} 2)
        math(EXPR j "${i} + 1")
        list(GET pairs ${i} from)
        list(GET pairs ${j} to)
        string(FIND "${text}" "${from}" at)
        if(at EQUAL -1)
            message(FATAL_ERROR "${rel} changed upstream: \"${from}\" is gone. Check the patch in ${CMAKE_CURRENT_LIST_FILE}")
        endif()
        string(REPLACE "${from}" "${to}" text "${text}")
    endforeach()
    get_filename_component(name ${rel} NAME)
    file(WRITE ${GEN}/${name}.new "${text}")
    configure_file(${GEN}/${name}.new ${GEN}/${name} COPYONLY)
endfunction()

# similar/arch/sdl/gr.cpp, the SDL 1.2 video backend, defines
# gr_palette_load() without the const that palette.h declares (upstream only
# builds the OpenGL one these days).
dxx_patched_copy(similar/arch/sdl/gr.cpp
    "void gr_palette_load( palette_array_t &pal )" "void gr_palette_load(const palette_array_t &pal)"
    # gr_palette_load() finds the colours of the menu box darkening (fade
    # level 14) with gr_find_closest_color(), whose cache still holds indices
    # into the previous palette until the end of the function. Empty it
    # first. (No ";" in these texts: CMake would split the list on it.)
    "copy_bound_palette(gr_current_pal, pal)" "copy_bound_palette(gr_current_pal, pal), reset_computed_colors()"
    # gr_palette_load() and gr_set_mode() read every colour font again from
    # the HOG file, and the menus load the palette on every frame. Only when
    # the palette changed (port/fonts_tanmatsu.cpp, declared in
    # port/dxx_prefix.h).
    "gr_remap_color_fonts()" "::dxx_remap_color_fonts_if_changed()")

# Descent 1's title cards fade through gr_fade_table, which only suits the
# game palette: the Interplay and Parallax logos showed wrong colours. Fade
# the palette instead (port/title_fade_tanmatsu.cpp). Full brightness is set
# on every frame, which covers the hold, and the fade replaces the black
# rectangle (the gr_settransblend() calls around it then do nothing).
dxx_patched_copy(similar/main/titles.cpp
    "#include \"physfsrwops.h\"\n" "#include \"physfsrwops.h\"\n#include \"dxx_title_fade.h\"\n"
    "show_fullscr(ts.w_canv, ts.title_bm)" "show_fullscr(ts.w_canv, ts.title_bm), ::dxx_title_palette_fade(GR_FADE_LEVELS - 1)"
    "gr_rect(ts.w_canv, 0, 0, ts.w_canv.cv_bitmap.bm_w - 1, ts.w_canv.cv_bitmap.bm_h - 1, BM_XRGB(0, 0, 0))"
    "::dxx_title_palette_fade(visible_fade_level)")

# Without SDL_mixer, Rebirth plays the built-in HMP music only on Windows.
# Take the Windows paths on the badge too: port/dxx_songs_midi.h and
# port/music_tanmatsu.cpp.
dxx_patched_copy(similar/main/songs.cpp
    "#include <memory>\n" "#include <memory>\n#include \"dxx_songs_midi.h\"\n"
    "#ifdef _WIN32\n" "#if defined(_WIN32) || DXX_TANMATSU_MIDI\n"
    "#if defined(_WIN32) || DXX_USE_SDLMIXER\n" "#if defined(_WIN32) || DXX_TANMATSU_MIDI || DXX_USE_SDLMIXER\n"
    "#if defined(_WIN32)\n" "#if defined(_WIN32) || DXX_TANMATSU_MIDI\n"
    # Without SDL_mixer, SndDisableSdlMixer is always true, and this turns
    # built-in music off everywhere but on Windows.
    "#ifndef _WIN32\n" "#if !defined(_WIN32) && !DXX_TANMATSU_MIDI\n")
# ... and offer "Built-in/Addon music" in the sound options.
dxx_patched_copy(similar/main/menu.cpp
    # No Multiplayer row: the port starts no network, and the first socket
    # that a page behind that row opened stopped the app.
    "#if DXX_USE_UDP\n\topen_multiplayer_submenu," "#if 0\n\topen_multiplayer_submenu,"
    "#if DXX_USE_UDP\n\tnm_set_item_menu(m[main_menu_item_index::open_multiplayer_submenu]" "#if 0\n\tnm_set_item_menu(m[main_menu_item_index::open_multiplayer_submenu]"
    "#if DXX_USE_UDP\n\t\tcase main_menu_item_index::open_multiplayer_submenu:" "#if 0\n\t\tcase main_menu_item_index::open_multiplayer_submenu:"
    "#if DXX_USE_SDLMIXER || defined(_WIN32)\n" "#if DXX_USE_SDLMIXER || defined(_WIN32) || DXX_TANMATSU_MIDI\n")

# The default resolution is the panel's own 800x480 (5:3), not 1024x768,
# which the badge does not have (the game then falls back to 640x480).
dxx_patched_copy(similar/main/config.cpp
    "CGameCfg.ResolutionX = 1024" "CGameCfg.ResolutionX = 800"
    "CGameCfg.ResolutionY = 768" "CGameCfg.ResolutionY = 480"
    "CGameCfg.AspectY = 4" "CGameCfg.AspectY = 5")

# Without a descent.cfg (the first start) ReadConfigFile() returns before it
# copies that default to Game_screen_mode, which starts at 1024x768: the
# game fell back to 640x480 and saved that.
dxx_patched_copy(similar/main/game.cpp
    "initial_large_game_screen_mode{1024, 768}" "initial_large_game_screen_mode{800, 480}")

# The preview picture of a saved game. The texture mapper draws into the
# current canvas, not into the one that render_frame() gets, so the picture
# stayed empty and the scene landed on the screen.
dxx_patched_copy(similar/main/state.cpp
    "render_frame(*cnv, 0, window)"
    "if (auto *const before = grd_curcanv) gr_set_current_canvas(*cnv), render_frame(*cnv, 0, window), gr_set_current_canvas(*before)"
    # The list of saved games scaled that picture to 200x120 in a frame of
    # 100x50: only its top left quarter showed.
    "{i2f(THUMBNAIL_W * 2), i2f(THUMBNAIL_H * 24 / 10)}"
    "{i2f(temp_canv->cv_bitmap.bm_w), i2f(temp_canv->cv_bitmap.bm_h)}"
    # A save over a slot named "-empty-" gets the level's name too, see
    # newmenu.cpp below.
    "if (!existing_savegame_found && savegame_description)" "if (savegame_description)")

# A save accepted without typing a name was called "-empty-", as a free slot
# is: the prepared name ("Level 1") was overwritten with the row's text.
dxx_patched_copy(similar/main/newmenu.cpp
    "im.saved_text.copy_if(i.text)"
    "if (d_stricmp(i.text, TXT_EMPTY)) im.saved_text.copy_if(i.text)")

# A button that closes a window is turned into a key, and the window is gone
# when that returns: do not ask it afterwards whether it is modal (a read of
# freed memory).
#
# event_flush() stops at the first look that gives less than 128 events, but
# the gamepad gives its presses one at a time (pump_pad(), sdl12_events.c): ask
# until nothing comes, or a press from before would work on the new page.
dxx_patched_copy(common/arch/sdl/event.cpp
    "if (peep != events.size())" "if (peep <= 0)"
    "if (handled == window_event_result::deleted) // break away"
    "if (handled != window_event_result::ignored) // break away")

# New pilots fly with the keyboard, a USB gamepad and a USB mouse; on SDL 1.2
# Rebirth turns only the keyboard on. Players can turn either off in
# Options > Controls.
dxx_patched_copy(similar/main/playsave.cpp
    "? CONTROL_USING_JOYSTICK  // Enable joystick by default for SDL2 GameController\n\t\t: 0"
    "? CONTROL_USING_JOYSTICK  // Enable joystick by default for SDL2 GameController\n\t\t: (CONTROL_USING_JOYSTICK | CONTROL_USING_MOUSE)")

# A player file can bind a joystick axis that this build does not have (one
# from a PC, with more axes): ignore it instead of throwing out_of_range on
# every frame. Also guards the mouse axes.
# New pilots: twin-stick defaults for the USB gamepad, as Rebirth gives SDL2
# game controllers. Right stick pitch (inverted, up is nose up) and turn,
# left stick slide left/right and throttle. Axes: 0 left x, 1 left y,
# 2 right x, 3 right y (port/usb_hid.c).
dxx_patched_copy(similar/main/kconfig.cpp
    "\tif (value == 255)\n\t\treturn" "\tif (value >= N)\n\t\treturn"
    "\t\t * the axes.\n\t\t */\n\t\t// Pitch up/down\n\t\t0x1,\n\t\t// Invert pitch\n\t\t0x0,\n\t\t// Turn left/right\n\t\t0x0,\n\t\t// Invert turn\n\t\t0x0,\n\t\t// Slide left/right\n\t\t0xff,\n\t\t// Invert slide left/right\n\t\t0x0,\n\t\t// Slide up/down\n\t\t0xff,\n\t\t// Invert slide up/down\n\t\t0x0,\n\t\t// Bank left/right\n\t\t0xff,\n\t\t// Invert bank left/right\n\t\t0x0,\n\t\t// Throttle\n\t\t0xff,"
    "\t\t * the axes.\n\t\t */\n\t\t// Pitch up/down\n\t\t0x3,\n\t\t// Invert pitch\n\t\t0x1,\n\t\t// Turn left/right\n\t\t0x2,\n\t\t// Invert turn\n\t\t0x0,\n\t\t// Slide left/right\n\t\t0x0,\n\t\t// Invert slide left/right\n\t\t0x0,\n\t\t// Slide up/down\n\t\t0xff,\n\t\t// Invert slide up/down\n\t\t0x0,\n\t\t// Bank left/right\n\t\t0xff,\n\t\t// Invert bank left/right\n\t\t0x0,\n\t\t// Throttle\n\t\t0x1,")

list(APPEND engine_srcs ${GEN}/kconfig.cpp ${GEN}/gr.cpp ${GEN}/songs.cpp ${GEN}/menu.cpp ${GEN}/config.cpp ${GEN}/titles.cpp ${GEN}/game.cpp
    ${GEN}/event.cpp ${GEN}/newmenu.cpp ${GEN}/state.cpp ${GEN}/playsave.cpp
    # Uses Rebirth's headers, so it is built like the engine
    ${CMAKE_CURRENT_LIST_DIR}/port/music_tanmatsu.cpp
    ${CMAKE_CURRENT_LIST_DIR}/port/fps_tanmatsu.cpp
    ${CMAKE_CURRENT_LIST_DIR}/port/fonts_tanmatsu.cpp
    ${CMAKE_CURRENT_LIST_DIR}/port/title_fade_tanmatsu.cpp
    ${CMAKE_CURRENT_LIST_DIR}/port/pad_tanmatsu.cpp)

set(port_srcs
    port/dxx_tanmatsu.cpp
    port/sdl12_core.c
    port/sdl12_video.c
    port/sdl12_events.c
    port/sdl12_audio.c
    port/sdl12_image.c
    port/usb_hid.c
    port/autorun.c
    port/cardtest.c
    port/refresh_watch.c
    port/display.c
    port/audio.c
    port/tpk_audio_launcher.c
    port/crashlog.c
    port/sdlog.c
)

idf_component_register(
    SRCS ${engine_srcs} ${port_srcs}
    INCLUDE_DIRS port
    PRIV_INCLUDE_DIRS shim ${R}/common/include ${R}/common/main ${R} ${R}/d1x-rebirth/main ${GEN}
    PRIV_REQUIRES physfs adlmidi badge-bsp badge_hid nvs_flash bootloader_support esp_driver_dma esp_driver_i2s esp_netif lwip esp_lcd esp_driver_ppa esp_mm esp_timer
    LDFRAGMENTS linker.lf
)

# similar/main/kconfig.cpp includes a table of which control is above, below,
# left and right of which in the controls menu. Upstream's SCons file makes it
# from the preprocessed kconfig.ui-table.cpp with a Python script; do the same.
add_custom_command(
    OUTPUT ${GEN}/kconfig.udlr.h
    COMMAND ${CMAKE_CXX_COMPILER} -E -std=gnu++23 -DDXX_BUILD_DESCENT=1
            -DDXX_KCONFIG_UI_ENUM=DXX_KCONFIG_UI_ENUM -DDXX_KCONFIG_UI_LABEL=DXX_KCONFIG_UI_LABEL -Dkc_item=kc_item
            -I${CMAKE_CURRENT_LIST_DIR}/port -I${R}/common/include -I${R}/common/main -I${R} -I${R}/d1x-rebirth/main
            ${R}/similar/main/kconfig.ui-table.cpp -o ${GEN}/kconfig.ui-table.i
    COMMAND ${python} ${R}/similar/main/generate-kconfig-udlr.py ${GEN}/kconfig.ui-table.i ${GEN}/kconfig.udlr.h
    DEPENDS ${R}/similar/main/kconfig.ui-table.cpp ${R}/similar/main/generate-kconfig-udlr.py
    VERBATIM
)
add_custom_target(dxx_kconfig_udlr DEPENDS ${GEN}/kconfig.udlr.h)
add_dependencies(${COMPONENT_LIB} dxx_kconfig_udlr)
set_property(SOURCE ${GEN}/kconfig.cpp APPEND PROPERTY OBJECT_DEPENDS ${GEN}/kconfig.udlr.h)

target_compile_definitions(${COMPONENT_LIB} PRIVATE
    DXX_BUILD_DESCENT=1
    DXX_USE_SHAREPATH=0
    NDEBUG
    RELEASE
    PHYSFS_DEPRECATED=
    __STDC_FORMAT_MACROS
    # Upstream's version as major,minor,micro (common/main/vers_id.h)
    "DXX_VERSION_SEQ=0,61,0"
    # Built-in music through libADLMIDI (port/music_tanmatsu.cpp)
    DXX_TANMATSU_MIDI=1
)
# What upstream's SCons file puts on the command line of a few files.
set_property(SOURCE ${R}/similar/main/inferno.cpp APPEND PROPERTY COMPILE_DEFINITIONS
    DXX_git_commit=tanmatsu DXX_git_describe=tanmatsu)
# " Tanmatsu" after the name in the version string
set_property(SOURCE ${R}/similar/main/vers_id.cpp APPEND PROPERTY COMPILE_DEFINITIONS
    "DESCENT_VERSION_EXTRA=84,97,110,109,97,116,115,117")

set_source_files_properties(${engine_srcs} PROPERTIES COMPILE_OPTIONS
    "-std=gnu++23;-funsigned-char;-w;-include;${CMAKE_CURRENT_LIST_DIR}/port/dxx_prefix.h")
# The copy includes kconfig.ui-table.cpp from beside the original.
set_property(SOURCE ${GEN}/kconfig.cpp APPEND PROPERTY COMPILE_OPTIONS
    -include ${GEN}/kconfig.udlr.h -iquote ${R}/similar/main)
# Code that never runs while flying, small instead of fast: it keeps the app
# under the 2 MB app partition. Network play, demos, menus, scores, saved
# games, the briefing and the settings files.
set_property(SOURCE
    ${R}/similar/main/net_udp.cpp ${R}/similar/main/multi.cpp ${R}/similar/main/multibot.cpp
    ${R}/similar/main/newdemo.cpp ${R}/similar/main/kmatrix.cpp ${R}/similar/main/credits.cpp
    ${GEN}/newmenu.cpp ${R}/similar/main/scores.cpp ${GEN}/state.cpp
    ${GEN}/menu.cpp ${GEN}/config.cpp ${GEN}/playsave.cpp ${GEN}/titles.cpp
    APPEND PROPERTY COMPILE_OPTIONS -Os)

target_compile_options(${COMPONENT_LIB} PRIVATE -O2)

# Unattended test runs (port/autorun.c) keep their files, and the game its
# pilots and saves, in the game's folder, or in the one given with make build
# AUTORUN_DIR=/sd/<folder>.
if(DXX_AUTORUN_DIR)
    set_property(SOURCE port/autorun.c port/dxx_tanmatsu.cpp APPEND PROPERTY COMPILE_DEFINITIONS "DXX_AUTORUN_DIR=\"${DXX_AUTORUN_DIR}\"")
endif()

# exit() goes back to the launcher (port/dxx_tanmatsu.cpp)
target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=exit")
# A file buffer of 64 KB, not of the file's size (port/dxx_tanmatsu.cpp)
target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=PHYSFS_setBuffer")
# Unattended runs time the panel's refreshes (port/refresh_watch.c)
if(NOT DXX_RELEASE OR DXX_RELEASE_TEST)
    target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=dw_gdma_channel_enable_ctrl")
endif()
# Keep a crash report for the next run (port/crashlog.c)
if(NOT DXX_RELEASE)
    target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=esp_panic_handler")
    # Time the OPL3 emulator for the log (port/music_tanmatsu.cpp)
    target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=_ZN5DBOPL7Handler11GenerateArrEPsPj")
endif()
