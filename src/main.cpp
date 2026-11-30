#define SDL_MAIN_USE_CALLBACKS 1

#include <print>
#include <cstdint>
#include <string>
#include <array>
#include <cstdlib>
#include <string_view>
#include <fstream>
#include <vector>
#include <span>
#include <cstring>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"

#include "ps1.hpp"
#include "memory.hpp"
#include "cpu.hpp"

#include "roboto.h"
#include "icons.h"
#include "logo.h"

#include "IconsMaterialSymbols.h"

constexpr std::string_view title = "Dragostation";

constexpr std::array<std::string_view, 32> register_alias = {
    "zero", "at", "v0", "v1", "a0", "a1", "a2", "a2",
    "t0", "t1", "t2", "t3", "t4", "t5", "t6", "t7",
    "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7",
    "t8", "t9", "k0", "k1", "gp", "sp", "fp", "ra"
};

static constexpr uint64_t frame_target = 1.666667e+7;

struct AppState {
    SDL_Window* window;
    SDL_Renderer* renderer;
    SDL_Texture* vram_texture;

    ImGuiIO* io;
    ImVec4 clear_color = {0.0509f, 0.0235f, 0.0588f, 1.0f};

    const std::array<uint16_t, 0x80000>& vram;

    uint64_t last_frame = 0; // next frame deadline (ns)

    bool show_cpu_state = true;
    bool show_vram = true;

    Ps1 ps1;

    AppState(std::span<const uint8_t> bios_buffer);
};

AppState::AppState(std::span<const uint8_t> bios_buffer) :
    ps1(bios_buffer),
    vram (ps1.get_vram())
{

}

std::optional<std::vector<uint8_t>> open_file(std::string path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);

    if (!file) {
        return std::nullopt;
    }

    int file_size = file.tellg();
    file.seekg(std::ios::beg);

    std::vector<uint8_t> result(file_size);
    file.read(reinterpret_cast<char*>(result.data()), file_size);

    return result;
}

SDL_AppResult SDL_AppInit(void **appstate, int argc, char **argv) {
    if (argc != 3) {
        std::println("Usage - [BIOS path] [*.exe path]");
        return SDL_APP_FAILURE;
    }

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::println("Error: SDL_Init(): {}", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    std::optional<std::vector<uint8_t>> bios = open_file(argv[1]);

    if (bios == std::nullopt) {
        std::println("Failed to open BIOS.");
        return SDL_APP_FAILURE;
    }

    AppState* state = new AppState(bios.value());
    *appstate = state;

    bios.value().clear();
    bios.value().shrink_to_fit();

    std::optional<std::vector<uint8_t>> exe = open_file(argv[2]);

    if (exe == std::nullopt) {
        std::println("Failed to open BIOS.");
        return SDL_APP_FAILURE;
    }

    state->ps1.load_exe(exe.value());

    float scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    SDL_WindowFlags window_flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN | SDL_WINDOW_MAXIMIZED | SDL_WINDOW_HIGH_PIXEL_DENSITY; //NORMAL
    // SDL_WindowFlags window_flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN | SDL_WINDOW_MAXIMIZED | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_FILL_DOCUMENT; //EMSCRIPTNE

    int width = 1280 * scale;
    int height = 800 * scale;

    state->window = SDL_CreateWindow(title.data(), width, height, window_flags);

    if (state->window == nullptr) {
        std::println("Error: SDL_CreateWindow(): {}", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    state->renderer = SDL_CreateRenderer(state->window, nullptr);

    if (state->renderer == nullptr) {
        std::println("Error: SDL_CreateRenderer(): {}", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    state->vram_texture = SDL_CreateTexture(state->renderer, SDL_PIXELFORMAT_XRGB1555, SDL_TEXTUREACCESS_STREAMING, 1024, 512);

    if (state->vram_texture == nullptr) {
        std::println("Error: SDL_CreateTexture(): {}", SDL_GetError());
    }

    SDL_SetTextureScaleMode(state->vram_texture, SDL_SCALEMODE_NEAREST);

    SDL_IOStream* icon_stream = SDL_IOFromConstMem(icon_data, icon_length);

    if (icon_stream == nullptr) {
        std::println("Error: SDL_IOFromConstMem(): {}", SDL_GetError());
    }

    SDL_Surface* icon_surface = SDL_LoadPNG_IO(icon_stream, true);

    if (icon_surface == nullptr) {
        std::println("Error: SDL_LoadPNG_IO(): {}", SDL_GetError());
    }

    if (!SDL_SetWindowIcon(state->window, icon_surface)) {
        std::println("Error: SDL_SetWindowIcon(): {}", SDL_GetError());
    }

    SDL_DestroySurface(icon_surface);

    SDL_SetRenderVSync(state->renderer, 0);
    SDL_SetWindowPosition(state->window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    SDL_ShowWindow(state->window);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    state->io = &ImGui::GetIO();

    state->io->ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    state->io->ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

    ImGuiStyle& style = ImGui::GetStyle();
    
    ImVec4* colors = style.Colors;
    colors[ImGuiCol_Text]                   = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_TextDisabled]           = ImVec4(0.50f, 0.50f, 0.50f, 1.00f);
    colors[ImGuiCol_WindowBg]               = ImVec4(0.09f, 0.07f, 0.11f, 1.00f);
    colors[ImGuiCol_ChildBg]                = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_PopupBg]                = ImVec4(0.09f, 0.07f, 0.11f, 1.00f);
    colors[ImGuiCol_Border]                 = ImVec4(0.43f, 0.43f, 0.50f, 0.50f);
    colors[ImGuiCol_BorderShadow]           = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_FrameBg]                = ImVec4(0.33f, 0.16f, 0.48f, 0.54f);
    colors[ImGuiCol_FrameBgHovered]         = ImVec4(0.33f, 0.16f, 0.48f, 0.40f);
    colors[ImGuiCol_FrameBgActive]          = ImVec4(0.33f, 0.16f, 0.48f, 0.67f);
    colors[ImGuiCol_TitleBg]                = ImVec4(0.16f, 0.07f, 0.27f, 1.00f);
    colors[ImGuiCol_TitleBgActive]          = ImVec4(0.33f, 0.16f, 0.48f, 1.00f);
    colors[ImGuiCol_TitleBgCollapsed]       = ImVec4(0.19f, 0.11f, 0.24f, 1.00f);
    colors[ImGuiCol_MenuBarBg]              = ImVec4(0.18f, 0.11f, 0.22f, 1.00f);
    colors[ImGuiCol_ScrollbarGrab]          = ImVec4(0.31f, 0.21f, 0.37f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabHovered]   = ImVec4(0.41f, 0.28f, 0.49f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabActive]    = ImVec4(0.44f, 0.27f, 0.55f, 1.00f);
    colors[ImGuiCol_CheckMark]              = ImVec4(0.55f, 0.40f, 0.67f, 1.00f);
    colors[ImGuiCol_CheckboxSelectedBg]     = ImVec4(0.33f, 0.16f, 0.48f, 0.90f);
    colors[ImGuiCol_SliderGrab]             = ImVec4(0.33f, 0.16f, 0.48f, 1.00f);
    colors[ImGuiCol_SliderGrabActive]       = ImVec4(0.33f, 0.16f, 0.48f, 1.00f);
    colors[ImGuiCol_Button]                 = ImVec4(0.33f, 0.16f, 0.48f, 0.77f);
    colors[ImGuiCol_ButtonHovered]          = ImVec4(0.33f, 0.16f, 0.48f, 1.00f);
    colors[ImGuiCol_ButtonActive]           = ImVec4(0.25f, 0.12f, 0.36f, 1.00f);
    colors[ImGuiCol_Header]                 = ImVec4(0.33f, 0.16f, 0.48f, 0.31f);
    colors[ImGuiCol_HeaderHovered]          = ImVec4(0.33f, 0.16f, 0.48f, 0.80f);
    colors[ImGuiCol_Separator]              = ImVec4(0.43f, 0.43f, 0.50f, 0.50f);
    colors[ImGuiCol_SeparatorHovered]       = ImVec4(0.33f, 0.16f, 0.48f, 0.78f);
    colors[ImGuiCol_SeparatorActive]        = ImVec4(0.33f, 0.16f, 0.48f, 0.95f);
    colors[ImGuiCol_ResizeGrip]             = ImVec4(0.39f, 0.23f, 0.53f, 0.57f);
    colors[ImGuiCol_ResizeGripHovered]      = ImVec4(0.33f, 0.16f, 0.48f, 0.67f);
    colors[ImGuiCol_ResizeGripActive]       = ImVec4(0.33f, 0.16f, 0.48f, 0.95f);
    colors[ImGuiCol_InputTextCursor]        = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_TabHovered]             = ImVec4(0.51f, 0.22f, 0.75f, 0.74f);
    colors[ImGuiCol_Tab]                    = ImVec4(0.33f, 0.16f, 0.48f, 0.86f);
    colors[ImGuiCol_TabSelected]            = ImVec4(0.46f, 0.23f, 0.65f, 1.00f);
    colors[ImGuiCol_TabSelectedOverline]    = ImVec4(0.33f, 0.16f, 0.48f, 1.00f);
    colors[ImGuiCol_TabDimmed]              = ImVec4(0.33f, 0.15f, 0.48f, 0.97f);
    colors[ImGuiCol_TabDimmedSelected]      = ImVec4(0.33f, 0.16f, 0.48f, 1.00f);
    colors[ImGuiCol_TabDimmedSelectedOverline]  = ImVec4(0.50f, 0.50f, 0.50f, 0.00f);
    colors[ImGuiCol_PlotLines]              = ImVec4(0.61f, 0.61f, 0.61f, 1.00f);
    colors[ImGuiCol_PlotLinesHovered]       = ImVec4(1.00f, 0.43f, 0.35f, 1.00f);
    colors[ImGuiCol_PlotHistogram]          = ImVec4(0.90f, 0.70f, 0.00f, 1.00f);
    colors[ImGuiCol_PlotHistogramHovered]   = ImVec4(1.00f, 0.60f, 0.00f, 1.00f);
    colors[ImGuiCol_TableRowBg]             = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_TableRowBgAlt]          = ImVec4(1.00f, 1.00f, 1.00f, 0.06f);
    colors[ImGuiCol_TextLink]               = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
    colors[ImGuiCol_TextSelectedBg]         = ImVec4(0.26f, 0.59f, 0.98f, 0.35f);
    colors[ImGuiCol_TreeLines]              = ImVec4(0.43f, 0.43f, 0.50f, 0.50f);
    colors[ImGuiCol_DragDropTarget]         = ImVec4(1.00f, 1.00f, 0.00f, 0.90f);
    colors[ImGuiCol_DragDropTargetBg]       = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_UnsavedMarker]          = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_NavCursor]              = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
    colors[ImGuiCol_NavWindowingHighlight]  = ImVec4(1.00f, 1.00f, 1.00f, 0.70f);
    colors[ImGuiCol_NavWindowingDimBg]      = ImVec4(0.80f, 0.80f, 0.80f, 0.20f);
    colors[ImGuiCol_ModalWindowDimBg]       = ImVec4(0.80f, 0.80f, 0.80f, 0.35f);
    colors[ImGuiCol_HeaderActive]           = ImVec4(0.38f, 0.19f, 0.55f, 1.00f);
    colors[ImGuiCol_TableBorderStrong]      = ImVec4(0.33f, 0.24f, 0.41f, 1.00f);
    colors[ImGuiCol_TableHeaderBg]          = ImVec4(0.24f, 0.13f, 0.33f, 1.00f);
    colors[ImGuiCol_TableBorderLight]       = ImVec4(0.35f, 0.23f, 0.45f, 1.00f);
    colors[ImGuiCol_ScrollbarBg]            = ImVec4(0.02f, 0.02f, 0.02f, 0.17f);

    style.FrameRounding = 2.0f;
    style.GrabRounding = 1.0f;
    style.WindowBorderSize = 1.0f;
    style.ScrollbarSize = 9.0f;

    style.ScaleAllSizes(scale);
    style.FontScaleDpi = scale;
    
    ImGui_ImplSDL3_InitForSDLRenderer(state->window, state->renderer);
    ImGui_ImplSDLRenderer3_Init(state->renderer);

    state->io->Fonts->AddFontFromMemoryCompressedBase85TTF(roboto_compressed_data_base85, 17.0f);

    ImFontConfig icon_cfg;
    icon_cfg.MergeMode = true;
    icon_cfg.GlyphMinAdvanceX = 13.0f;
    icon_cfg.GlyphOffset.y = 4.0f;

    state->io->Fonts->AddFontFromMemoryCompressedBase85TTF(icons_compressed_data_base85, 22.0f, &icon_cfg);
    state->io->IniFilename = nullptr;

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate) {
    AppState* state = static_cast<AppState*>(appstate);

    if (SDL_GetWindowFlags(state->window) & SDL_WINDOW_MINIMIZED) {
        SDL_Delay(10);
        return SDL_APP_CONTINUE;
    }

    uint64_t now = SDL_GetTicksNS();

    if (state->last_frame == 0 || now > state->last_frame + frame_target * 4) {
        state->last_frame = now;
    }

    if (now < state->last_frame) {
        SDL_DelayPrecise(state->last_frame - now);
    }

    state->last_frame += frame_target;
    state->ps1.run_frame();

    void* vram_texture_buffer;
    int vram_buffer_pitch;

    SDL_LockTexture(state->vram_texture, nullptr, &vram_texture_buffer, &vram_buffer_pitch);

    uint16_t* pixels = static_cast<uint16_t*>(vram_texture_buffer);
    std::memcpy(vram_texture_buffer, state->vram.data(), 1024 * 512 * sizeof(uint16_t));

    SDL_UnlockTexture(state->vram_texture);

    bool b;
    float f;

    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    if (ImGui::BeginMainMenuBar()) {

        if (ImGui::BeginMenu("File")) {

            ImGui::MenuItem(ICON_MS_FILE_OPEN " Open File");
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Settings")) {
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Tools")) {

            ImGui::MenuItem(ICON_MS_CODE " TTY log");
            ImGui::MenuItem(ICON_MS_MEMORY " CPU state", nullptr, &state->show_cpu_state);
            ImGui::MenuItem(ICON_MS_TEXTURE " VRAM viewer", nullptr, &state->show_vram);

            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }

    ImGui::PopStyleVar();

    if (state->show_cpu_state) {
        const Cpu::ReadOnlyState cpu_state = state->ps1.get_cpu_state();

        ImGui::Begin("CPU State", &state->show_cpu_state, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysAutoResize); //ImGuiWindowFlags_AlwaysAutoResize

        ImGui::Text("General Purpose Registers");

        if (ImGui::BeginTable("gpr-table", 6, ImGuiTableFlags_BordersInnerV)) {
            ImGui::TableSetupScrollFreeze(0, 1);

            ImGui::TableSetupColumn("Register", ImGuiTableColumnFlags_WidthFixed, 60);
            ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthFixed, 50);
            ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthFixed, 120);

            ImGui::TableSetupColumn("Register", ImGuiTableColumnFlags_WidthFixed, 60);
            ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthFixed, 50);
            ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthFixed, 120);

            ImGui::TableHeadersRow();

            for (int i = 0; i < 0x10; i++) {
                unsigned int left_i = i;
                unsigned int right_i = i + 0x10;

                std::string left_name = "r" + std::to_string(left_i);
                std::string right_name = "r" + std::to_string(right_i);
                
                ImGui::TableNextRow();

                ImGui::TableSetColumnIndex(0);
                ImGui::Text(left_name.c_str());
                ImGui::TableSetColumnIndex(1);
                ImGui::Text("$%s", register_alias[left_i].data());
                ImGui::TableSetColumnIndex(2);
                ImGui::Text("0x%08X", cpu_state.reg[left_i]);

                // if (ImGui::IsItemHovered()) {
                //     ImGui::SetTooltip("Decimal: %lu", cpu_state.reg[left_i]);
                // }

                ImGui::TableSetColumnIndex(3);
                ImGui::Text(right_name.c_str());
                ImGui::TableSetColumnIndex(4);
                ImGui::Text("$%s", register_alias[right_i].data());
                ImGui::TableSetColumnIndex(5);
                ImGui::Text("0x%08X", cpu_state.reg[right_i]);

                // if (ImGui::IsItemHovered()) {
                //     ImGui::SetTooltip("Decimal: %lu", cpu_state.reg[right_i]);
                // }
            }

            ImGui::EndTable();
        }

        ImGui::Spacing();

        ImGui::Text("Special Registers");

        if (ImGui::BeginTable("special-reg-table", 2, ImGuiTableFlags_BordersInnerV)) {

            ImGui::TableSetupScrollFreeze(0, 1);

            ImGui::TableSetupColumn("Register", ImGuiTableColumnFlags_WidthFixed, 50);
            ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthFixed, 120);
            
            ImGui::TableHeadersRow();

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::Text("PC");
            ImGui::TableSetColumnIndex(1);
            ImGui::Text("0x%08X", cpu_state.pc);

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::Text("HI");
            ImGui::TableSetColumnIndex(1);
            ImGui::Text("0x%08X", cpu_state.hi);

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::Text("LO");
            ImGui::TableSetColumnIndex(1);
            ImGui::Text("0x%08X", cpu_state.lo);

            ImGui::EndTable();
        }

        ImGui::End();
    }

    // if (state->show_vram) {
    //     ImGui::Begin("VRAM Viewer", &state->show_vram, ImGuiWindowFlags_AlwaysAutoResize);

    //     ImDrawList* draw_list = ImGui::GetWindowDrawList();
    //     ImGuiPlatformIO& platform_io = ImGui::GetPlatformIO();

    //     draw_list->AddCallback(platform_io.DrawCallback_SetSamplerNearest, nullptr);

    //     ImGui::Image((ImTextureID)(intptr_t)state->vram_texture, ImVec2(1024, 512));

    //     draw_list->AddCallback(platform_io.DrawCallback_ResetRenderState, nullptr);

    //     ImGui::End();
    // }

    ImGui::Render();

    SDL_SetRenderScale(state->renderer, state->io->DisplayFramebufferScale.x, state->io->DisplayFramebufferScale.y);
    SDL_SetRenderDrawColorFloat(state->renderer, state->clear_color.x, state->clear_color.y, state->clear_color.z, state->clear_color.w);

    SDL_RenderClear(state->renderer);

    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), state->renderer);
    SDL_RenderPresent(state->renderer);

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
    ImGui_ImplSDL3_ProcessEvent(event);

    switch (event->type) {
        case SDL_EVENT_QUIT:
            return SDL_APP_SUCCESS;
    }

    return SDL_APP_CONTINUE;
}


void SDL_AppQuit(void *appstate, SDL_AppResult result) {
    AppState* state = static_cast<AppState*>(appstate);

    if (state == nullptr) {
        return;
    }

    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    
    ImGui::DestroyContext();

    SDL_DestroyRenderer(state->renderer);
    SDL_DestroyWindow(state->window);
}