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
}