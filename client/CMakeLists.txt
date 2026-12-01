target_sources(taller_client
    PRIVATE
    # .cpp files
    # principal
    main.cpp
    client.cpp
    # audio
    audio/audio_player.cpp
    audio/audio_tracks.cpp
    # red
    network/client_protocol.cpp
    network/client_receiver.cpp
    network/client_sender.cpp
    network/connection.cpp
    # lobby (Qt)
    lobby/lobby.cpp
    lobby/lobby_style.cpp
    lobby/saved_games.cpp
    lobby/local_games.cpp
    lobby/windows/character_window.cpp
    lobby/windows/connection_window.cpp
    lobby/windows/lobby_menu.cpp
    lobby/windows/lobby_window.cpp
    lobby/windows/resume_window.cpp
    # personaje
    character/character.cpp
    character/character_paint.cpp
    character/character_sprite.cpp
    character/character_strips.cpp
    # partida
    game/game_loop.cpp
    game/game_state.cpp
    game/collect_popups.cpp
    game/input_handler.cpp
    game/movement_repeater.cpp
    # dibujo del mundo
    render/camera.cpp
    render/game_view.cpp
    render/map_renderer.cpp
    render/map_sprites.cpp
    render/player_renderer.cpp
    render/text_renderer.cpp
    render/texture_cache.cpp
    # HUD
    hud/chat/chat_box.cpp
    hud/chat/chat_view.cpp
    hud/clock_view.cpp
    hud/controls/controls_panel.cpp
    hud/controls/controls_panel_view.cpp
    hud/day_end/day_end_panel.cpp
    hud/day_end/day_end_panel_view.cpp
    hud/game_completed/game_completed_panel.cpp
    hud/game_completed/game_completed_panel_view.cpp
    hud/gift/gift_panel.cpp
    hud/gift/gift_panel_view.cpp
    hud/chest/chest_panel.cpp
    hud/chest/chest_panel_view.cpp
    hud/hotbar_view.cpp
    hud/item_sprites.cpp
    hud/item_icon_painter.cpp
    hud/selected_item_label.cpp
    hud/map/world_map.cpp
    hud/map/world_map_view.cpp
    hud/status_view.cpp
    hud/unconscious_view.cpp
    # configuración
    settings/audio_mixer.cpp
    settings/audio_settings.cpp
    settings/client_config.cpp
    settings/settings_panel.cpp
    settings/settings_panel_view.cpp
    PUBLIC
    # .h files
    # principal
    client.h
    # audio
    audio/audio_player.h
    audio/audio_tracks.h
    # red
    network/client_protocol.h
    network/client_receiver.h
    network/client_sender.h
    network/connection.h
    # lobby (Qt)
    lobby/lobby.h
    lobby/lobby_style.h
    lobby/saved_games.h
    lobby/local_games.h
    lobby/windows/character_window.h
    lobby/windows/connection_window.h
    lobby/windows/lobby_menu.h
    lobby/windows/lobby_window.h
    lobby/windows/resume_window.h
    # personaje
    character/character.h
    character/character_paint.h
    character/character_sprite.h
    character/character_strips.h
    # partida
    game/game_loop.h
    game/game_state.h
    game/collect_popups.h
    game/input_handler.h
    game/movement_repeater.h
    # dibujo del mundo
    render/camera.h
    render/game_view.h
    render/map_renderer.h
    render/map_sprites.h
    render/player_renderer.h
    render/sdl_subsystem.h
    render/text_renderer.h
    render/texture_cache.h
    render/window_size.h
    # HUD
    hud/chat/chat_box.h
    hud/chat/chat_view.h
    hud/clock_view.h
    hud/controls/controls_panel.h
    hud/controls/controls_panel_view.h
    hud/day_end/day_end_panel.h
    hud/day_end/day_end_panel_view.h
    hud/game_completed/game_completed_panel.h
    hud/game_completed/game_completed_panel_view.h
    hud/gift/gift_panel.h
    hud/gift/gift_panel_view.h
    hud/chest/chest_panel.h
    hud/chest/chest_panel_view.h
    hud/game_clock.h
    hud/hotbar_view.h
    hud/hud_style.h
    hud/item_sprites.h
    hud/item_icon_painter.h
    hud/selected_item_label.h
    hud/map/world_map.h
    hud/map/world_map_view.h
    hud/status_bar.h
    hud/status_view.h
    hud/unconscious_view.h
    # configuración
    settings/audio_mixer.h
    settings/audio_settings.h
    settings/client_config.h
    settings/settings_panel.h
    settings/settings_panel_view.h
    )
