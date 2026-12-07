// gui definitions and settings used in gui
#include "gui.hpp"
#include "settings.hpp"
#include "events.hpp"

// imgui
#include "dependencies/imgui/imgui.h"
#include "dependencies/imgui/backends/imgui_impl_win32.h"
#include "dependencies/imgui/backends/imgui_impl_dx11.h"

// directx
#include <d3d11.h>

// other includes
#include <stdio.h>

// global data
static float g_scale_factor = 0.0f;
static HWND g_hwnd = nullptr;
static WNDCLASSEXW g_wnd_cls = { };
static IDXGISwapChain* gp_swap_chain = nullptr;
static ID3D11Device* gp_d3d_dev = nullptr;
static ID3D11DeviceContext* gp_d3d_dev_ctx = nullptr;
static ID3D11RenderTargetView* gp_target_view = nullptr; 
static bool g_gui_running = true;
static bool g_swap_chain_occluded = false;
static int g_resize_width = 0;
static int g_resize_height = 0;

// forward declarations
LRESULT WINAPI wnd_proc(HWND, UINT, WPARAM, LPARAM);
bool create_d3d_device(HWND);
void create_target_view();
void cleanup_target_view();
void cleanup_d3d_device();

// forward declare message handler from imgui_impl_win32.cpp
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

// definitions
#define DEFAULT_WINDOW_WIDTH 1280
#define DEFAULT_WINDOW_HEIGHT 720

extern "C" bool gui_init() {
    // get scale factor for the main monitor
    ImGui_ImplWin32_EnableDpiAwareness();
    float scale_factor = ImGui_ImplWin32_GetDpiScaleForMonitor(MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY));
    g_scale_factor = scale_factor;

    // get the size of the primary monitor
    int monitor_width = GetSystemMetrics(SM_CXSCREEN);
    int monitor_height = GetSystemMetrics(SM_CYSCREEN);

    // create window
    g_wnd_cls = {
        sizeof(WNDCLASSEXW),
        CS_CLASSDC,
        wnd_proc,
        0,
        0,
        GetModuleHandle(nullptr),
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        L"terraria-chaos-mod",
        nullptr
    };
    RegisterClassExW(&g_wnd_cls);
    g_hwnd = CreateWindowW(
        g_wnd_cls.lpszClassName, 
        L"Terraria chaos mod", 
        WS_OVERLAPPEDWINDOW, 
        (monitor_width - DEFAULT_WINDOW_WIDTH) / 2, // x
        (monitor_height - DEFAULT_WINDOW_HEIGHT) / 2, // y
        DEFAULT_WINDOW_WIDTH * (int)scale_factor, // w
        DEFAULT_WINDOW_HEIGHT * (int)scale_factor, // h
        nullptr, 
        nullptr, 
        g_wnd_cls.hInstance, 
        nullptr
    );

    // validate the window was created
    if (g_hwnd == nullptr) {
        puts("failed to create window.");
        return false;
    }

    // initialize d3d
    if (!create_d3d_device(g_hwnd)) {
        cleanup_d3d_device();
        UnregisterClassW(g_wnd_cls.lpszClassName, g_wnd_cls.hInstance);
        return false;
    }

    // show the window
    ShowWindow(g_hwnd, SW_SHOWDEFAULT);
    UpdateWindow(g_hwnd);

    return true;
}

extern "C" void gui_init_imgui() {
    // create imgui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    // apply styling
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(g_scale_factor);
    style.FontScaleDpi = g_scale_factor;
    style.WindowBorderSize = 0.0f;

    // prevent the "imgui.ini" file being created
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;

    // setup backends
    ImGui_ImplWin32_Init(g_hwnd);
    ImGui_ImplDX11_Init(gp_d3d_dev, gp_d3d_dev_ctx);
}

extern "C" void gui_shutdown_imgui() {
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
}

extern "C" void gui_shutdown() {
    // cleanup d3d device
    cleanup_d3d_device();

    // destroy window
    DestroyWindow(g_hwnd);
    UnregisterClassW(g_wnd_cls.lpszClassName, g_wnd_cls.hInstance);
}

LRESULT WINAPI wnd_proc(HWND hwnd, UINT msg, WPARAM w_prm, LPARAM l_prm) {
    // call imgui wndproc handler
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, w_prm, l_prm)) {
        return true;
    }

    // handle certain messages
    switch (msg) {
        case WM_SIZE: {
            if (w_prm == SIZE_MINIMIZED) {
                return 0;
            }

            g_resize_width = (unsigned int)LOWORD(l_prm);
            g_resize_height = (unsigned int)HIWORD(l_prm);
            return 0;
        } break;
        case WM_DESTROY: {
            PostQuitMessage(EXIT_SUCCESS);
            return 0;
        } break;
    }

    return DefWindowProcW(hwnd, msg, w_prm, l_prm);
}

bool create_d3d_device(HWND) {
    // setup swap chain
    DXGI_SWAP_CHAIN_DESC desc = { 0 };
    RtlSecureZeroMemory(&desc, sizeof(DXGI_SWAP_CHAIN_DESC));
    desc.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    desc.OutputWindow = g_hwnd;
    desc.Windowed = 1;
    desc.BufferCount = 2;

    desc.SampleDesc.Count = 1;
    desc.SampleDesc.Quality = 0;

    desc.BufferDesc.Width = desc.BufferDesc.Height = 0;
    desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.BufferDesc.RefreshRate.Numerator = 60;
    desc.BufferDesc.RefreshRate.Denominator = 1;

    // create device & swap chain
    D3D_FEATURE_LEVEL r_feature_level;
    const D3D_FEATURE_LEVEL feature_level[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
    HRESULT result = D3D11CreateDeviceAndSwapChain(
        nullptr, 
        D3D_DRIVER_TYPE_HARDWARE, 
        nullptr, 
        0, 
        feature_level, 
        2, 
        D3D11_SDK_VERSION, 
        &desc, 
        &gp_swap_chain,
        &gp_d3d_dev,
        &r_feature_level,
        &gp_d3d_dev_ctx
    );
    if (result != S_OK) {
        return false;
    }

    // create render target
    create_target_view();

    return true;
}

void create_target_view() {
    // create render target
    ID3D11Texture2D* p_back_buffer;
    gp_swap_chain->GetBuffer(0, IID_PPV_ARGS(&p_back_buffer));
    gp_d3d_dev->CreateRenderTargetView(p_back_buffer, nullptr, &gp_target_view);
    p_back_buffer->Release();
}

void cleanup_target_view() {
    // release render target
    if (gp_target_view != nullptr) {
        gp_target_view->Release();
        gp_target_view = nullptr;
    }
}

void cleanup_d3d_device() {
    // release render target
    cleanup_target_view();

    // release swap chain
    if (gp_swap_chain != nullptr) {
        gp_swap_chain->Release();
        gp_swap_chain = nullptr;
    }

    // release d3d device context
    if (gp_d3d_dev_ctx != nullptr) {
        gp_d3d_dev_ctx->Release();
        gp_d3d_dev_ctx = nullptr;
    }

    // release d3d device
    if (gp_d3d_dev != nullptr) {
        gp_d3d_dev->Release();
        gp_d3d_dev = nullptr;
    }
}

extern "C" bool gui_should_close() {
    return !g_gui_running;
}

extern "C" void gui_poll_events() {
    MSG msg;
    while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
        if (msg.message == WM_QUIT) {
            g_gui_running = false;
        }
    }
}

extern "C" bool gui_begin_frame() {
    // check if the window is minimized or the screen is locked
    if (g_swap_chain_occluded && gp_swap_chain->Present(0, DXGI_PRESENT_TEST) == DXGI_STATUS_OCCLUDED) {
        // sleep here, this method is called from within a loop in main.rs where it calls continue from the main loop
        Sleep(100);
        return false;
    }

    // present call didnt return occluded, reset state variable
    g_swap_chain_occluded = false;

    // handle resizing
    if (g_resize_width != 0 || g_resize_height != 0) {
        cleanup_target_view();
        gp_swap_chain->ResizeBuffers(0, g_resize_width, g_resize_height, DXGI_FORMAT_UNKNOWN, 0);
        g_resize_width = g_resize_height = 0;
        create_target_view();
    }

    // start a new imgui frame
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    return true;
}

extern "C" void gui_end_frame() {
    // end imgui frame
    ImGui::Render();

    // clear background
    const float clear_bg_clr[4] = {.0f, .0f, .0f, 1.f};
    gp_d3d_dev_ctx->OMSetRenderTargets(1, &gp_target_view, nullptr);
    gp_d3d_dev_ctx->ClearRenderTargetView(gp_target_view, clear_bg_clr);

    // draw frame
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    // present frame
    HRESULT frame_result = gp_swap_chain->Present(1, 0);
    g_swap_chain_occluded = frame_result == DXGI_STATUS_OCCLUDED;
}

extern "C" void gui_draw() {
    // declare window flags
    const static ImGuiWindowFlags flags = 
        ImGuiWindowFlags_NoMove | 
        ImGuiWindowFlags_NoDecoration | 
        ImGuiWindowFlags_NoSavedSettings | 
        ImGuiWindowFlags_NoBringToFrontOnFocus /*| 
        ImGuiWindowFlags_MenuBar*/;
    
    // dev options
    static bool enable_dev_options = false;
    static bool enable_dev_events = false;
    static bool show_imgui_demo_window = false;

    // dev event options
    static bool dev_event_immune = false;

    // selected tab variable
    static int selected_tab = 0;

    // get viewport and set imgui window to fit in this viewport
    ImGuiViewport* p_viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(p_viewport->WorkPos);
    ImGui::SetNextWindowSize(p_viewport->WorkSize);

    // begin tcm_window
    if (ImGui::Begin("##tcm_window", nullptr, flags)) {
        // begin tcm_tabs
        if (ImGui::BeginTabBar("##tcm_tabs")) {
            if (ImGui::BeginTabItem("Votes")) {
                selected_tab = 0;
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Events")) {
                selected_tab = 1;
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Settings")) {
                selected_tab = 2;
                ImGui::EndTabItem();
            }
            
            ImGui::EndTabBar();
        } // end tcm_tabs

        // handle selected tab
        switch (selected_tab) {
            case 0: /* votes */ {
                ImGui::Text("%s: %d", get_event_name(event_ids[0]), event_votes[0]);
                ImGui::Text("%s: %d", get_event_name(event_ids[1]), event_votes[1]);
                ImGui::Text("%s: %d", get_event_name(event_ids[2]), event_votes[2]);
                ImGui::Text("%s: %d", get_event_name(event_ids[3]), event_votes[3]);
            } break;
            case 1: /* events */ {
                if (enable_dev_events) {
                    ImGui::Checkbox("Immune", &dev_event_immune);
                }
            } break;
            case 2: /* settings */ {
                // twitch connection settings
                ImGui::InputText("Twitch channel name", twitch_channel_name, MAX_PATH);
                //ImGui::InputText("Twitch API token", twitch_api_token, MAX_PATH, ImGuiInputTextFlags_Password);
                if (ImGui::Button("Connect to channel")) {
                    connect_to_twitch = true;
                }

                // voting settings
                ImGui::SliderInt("Voting time", &voting_time, 30, 180, "%d sec");

                // developer settings
                ImGui::Checkbox("Show developer options", &enable_dev_options);
                if (enable_dev_options) {
                    ImGui::Checkbox("Enable developer events", &enable_dev_events);
                    ImGui::Checkbox("Show ImGui demo", &show_imgui_demo_window);
                }
            } break;
        }

        ImGui::End();
    } // end tcm_window

    // show the imgui demo window if enabled
    if (enable_dev_options && show_imgui_demo_window) {
        ImGui::ShowDemoWindow();
    }
}