target_sources(rampage PRIVATE
    app/controls.cpp
    app/events.cpp
    app/gameplay.cpp
    app/menus.cpp
    app/navigation.cpp
    app/options.cpp
    app/presentation.cpp
    app/session.cpp
    app/settings.cpp
    app/slots.cpp

    assets/art.cpp
    assets/data.cpp
    assets/flc.cpp
    assets/packed_data.cpp
    assets/shade_table.cpp

    audio/audio.cpp
    audio/diagnostics.cpp
    audio/resources.cpp
    audio/score.cpp

    cinema/branding.cpp
    cinema/gallery.cpp
    cinema/movie.cpp

    persistence/save.cpp

    render/indexed_texture.cpp
    render/scene.cpp

    simulation/combat.cpp
    simulation/enemies.cpp
    simulation/game.cpp
    simulation/geometry.cpp
    simulation/inventory.cpp
    simulation/levels.cpp
    simulation/pursuit.cpp
    simulation/sight.cpp
    simulation/target.cpp

    ui/hud.cpp
    ui/hud_art.cpp
    ui/hud_pages.cpp
    ui/radar.cpp
    ui/settings.cpp
    ui/settings_menu.cpp
)
