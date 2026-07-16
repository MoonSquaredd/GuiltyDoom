cmake_minimum_required(VERSION 3.21)


add_library(GuiltyDoom SHARED
    am_map.c
    d_event.c
    d_items.c
    d_iwad.c
    d_loop.c
    d_main.c
    d_mode.c
    d_net.c
    doomdef.c
    doomgeneric.c
    doomgeneric_GGXXACPR.c
    doomstat.c
    dstrings.c
    dummy.c
    f_finale.c
    f_wipe.c
    g_game.c
    gusconf.c
    hu_lib.c
    hu_stuff.c
    i_cdmus.c
    icon.c
    i_endoom.c
    i_input.c
    i_joystick.c
    info.c
    i_scale.c
    i_sound.c
    i_system.c
    i_timer.c
    i_video.c
    m_argv.c
    m_bbox.c
    m_cheat.c
    m_config.c
    m_controls.c
    memio.c
    m_fixed.c
    m_menu.c
    m_misc.c
    m_random.c
    mus2mid.c
    p_ceilng.c
    p_doors.c
    p_enemy.c
    p_floor.c
    p_inter.c
    p_lights.c
    p_map.c
    p_maputl.c
    p_mobj.c
    p_plats.c
    p_pspr.c
    p_saveg.c
    p_setup.c
    p_sight.c
    p_spec.c
    p_switch.c
    p_telept.c
    p_tick.c
    p_user.c
    r_bsp.c
    r_data.c
    r_draw.c
    r_main.c
    r_plane.c
    r_segs.c
    r_sky.c
    r_things.c
    sha1.c
    sounds.c
    s_sound.c
    statdump.c
    st_lib.c
    st_stuff.c
    tables.c
    v_video.c
    w_checksum.c
    w_file.c
    w_file_stdc.c
    wi_stuff.c
    w_main.c
    w_wad.c
    z_zone.c
)
target_include_directories(GuiltyDoom PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/include
    GuiltyDoom
)
set_target_properties(GuiltyDoom PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${BIN_DIR}/GuiltyDoom
    PREFIX ""
    OUTPUT_NAME "GuiltyDoom"
)
target_link_options(GuiltyDoom PRIVATE
    -static
)

add_custom_command(
    OUTPUT ${BIN_DIR}/GuiltyDoom/config.json
    COMMAND ${CMAKE_COMMAND} -E make_directory ${BIN_DIR}
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/config.json
        ${BIN_DIR}/GuiltyDoom/config.json
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/config.json
    COMMENT "Copying GuiltyDoom config.json"
)
add_custom_target(GuiltyDoom_config ALL
    DEPENDS ${BIN_DIR}/GuiltyDoom/config.json
)
