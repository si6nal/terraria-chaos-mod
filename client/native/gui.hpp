#pragma once
#include <Windows.h>

extern "C" {
    bool gui_init();
    void gui_init_imgui();
    void gui_shutdown_imgui();
    void gui_shutdown();

    bool gui_should_close();
    void gui_poll_events();
    bool gui_begin_frame();
    void gui_end_frame();
    void gui_draw();

    extern char twitch_channel_name[MAX_PATH];
    //extern char twitch_api_token[MAX_PATH];
    extern bool connect_to_twitch;
}