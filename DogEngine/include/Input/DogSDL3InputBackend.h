#pragma once

// InputBackendSDL3.h - Backend de input sobre SDL3.
//
//     SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD);       // SDL_INIT_GAMEPAD es necesario para los mandos
//     ...
//     auto backend = std::make_unique<Dog::Sdl3InputBackend>(sdlWindow);
//     backend->SetEventPassthrough([&](const SDL_Event& e) {
//         if (e.type == SDL_EVENT_QUIT) running = false;
//         // resize, cierre de ventana, ImGui_ImplSDL3_ProcessEvent(&e), etc.
//     });
//     Dog::Input input(std::move(backend));
//
// Notas:
//  - PumpEvents() vacia la cola con SDL_PollEvent: ninguna otra parte del programa
//    debe hacerlo. Todo evento (tambien los que Input no usa, como SDL_EVENT_QUIT)
//    pasa antes por el callback de SetEventPassthrough.
//  - Activa SDL_StartTextInput en la ventana para recibir CharEvent.
//  - Los mandos se abren/cierran solos con SDL_EVENT_GAMEPAD_ADDED/REMOVED.

#include "IDogInputBackend.h"

#include <array>
#include <functional>

struct SDL_Window;
struct SDL_Gamepad;
union  SDL_Event;

class DogSDL3InputBackend final : public IDogInputBackend
{
public:
    explicit DogSDL3InputBackend(SDL_Window* window);
    ~DogSDL3InputBackend() override;

    DogSDL3InputBackend(const DogSDL3InputBackend&) = delete;
    DogSDL3InputBackend& operator=(const DogSDL3InputBackend&) = delete;

    // Recibe TODOS los eventos de SDL antes de que Input los procese.
    void SetEventPassthrough(std::function<void(const SDL_Event&)> callback);

    void        PumpEvents(std::vector<Dog::InputEvent>& out) override;
    bool        ReadGamepad(int slot, Dog::GamepadRawState& out) override;
    std::string GamepadName(int slot) const override;
    void        SetCursorMode(Dog::CursorMode mode) override;
    void        QueryMousePosition(double& x, double& y) const override;
    bool        LoadGamepadMappings(const std::filesystem::path& file) override;

private:
    void RescanGamepads();   // abre los mandos conectados que SDL reconozca como gamepad
    void OpenGamepad(std::uint32_t joystickId);
    void CloseGamepad(std::uint32_t joystickId);

    SDL_Window* m_window = nullptr;
    std::uint32_t m_windowId = 0;
    std::array<SDL_Gamepad*, Dog::kMaxGamepads> m_pads{};
    std::function<void(const SDL_Event&)>  m_passthrough;
};

std::unique_ptr<IDogInputBackend> CreateSDL3InputBackend(SDL_Window* window);
