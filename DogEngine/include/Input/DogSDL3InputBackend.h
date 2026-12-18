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

/**
* @brief SDL3 implementation of the IDogInputBackend interface, handling event polling, gamepad state,
*        cursor modes, and text input for SDL3 windows.
* 
* @author Claude
* @version 1.0
*/
class DogSDL3InputBackend final : public IDogInputBackend
{
public:
    /**
     * @brief Constructs the SDL3 input backend bound to the given window, enables text input, and scans gamepads.
     * @param window Non-null SDL_Window pointer associated with this input backend.
     */
    explicit DogSDL3InputBackend(SDL_Window* window);

    /**
     * @brief Destructor. Closes all open SDL gamepads and stops text input on the window.
     */
    ~DogSDL3InputBackend() override;

    DogSDL3InputBackend(const DogSDL3InputBackend&) = delete;
    DogSDL3InputBackend& operator=(const DogSDL3InputBackend&) = delete;

    // Recibe TODOS los eventos de SDL antes de que Input los procese.
    /**
     * @brief Registers a passthrough callback invoked for every SDL_Event before internal input processing.
     * @param callback Function receiving each polled SDL_Event.
     */
    DOGvoid SetEventPassthrough(std::function<DOGvoid(const SDL_Event&)> callback);

    /**
     * @brief Polls all pending SDL events, forwards them to the passthrough callback, and appends normalized events.
     * @param out Output vector receiving normalized Dog::InputEvent items.
     */
    DOGvoid     PumpEvents(std::vector<Dog::InputEvent>& out) override;

    /**
     * @brief Reads the normalized button and axis state of the SDL gamepad in the specified slot.
     * @param slot Gamepad slot index in [0, kMaxGamepads - 1].
     * @param out Output structure filled with the gamepad's state.
     * @return True if an active gamepad exists in the slot; false otherwise.
     */
    DOGbool     ReadGamepad(DOGint slot, Dog::GamepadRawState& out) override;

    /**
     * @brief Returns the SDL gamepad name for the given slot.
     * @param slot Gamepad slot index in [0, kMaxGamepads - 1].
     * @return Gamepad name string, or an empty string if unavailable.
     */
    std::string GamepadName(DOGint slot) const override;

    /**
     * @brief Configures the SDL window cursor visibility and relative mouse mode.
     * @param mode Target cursor mode (Normal, Hidden, or Locked).
     */
    DOGvoid     SetCursorMode(Dog::CursorMode mode) override;

    /**
     * @brief Queries the current global mouse cursor coordinates via SDL_GetMouseState.
     * @param x Output parameter receiving the X coordinate in pixels.
     * @param y Output parameter receiving the Y coordinate in pixels.
     */
    DOGvoid     QueryMousePosition(DOGdouble& x, DOGdouble& y) const override;

    /**
     * @brief Loads SDL gamepad mappings from a gamecontrollerdb.txt file and rescans connected gamepads.
     * @param file Path to the mapping file.
     * @return True if the file existed and mappings were loaded; false otherwise.
     */
    DOGbool     LoadGamepadMappings(const std::filesystem::path& file) override;

    /**
     * @brief Checks whether the SDL gamepad in the specified slot supports motor rumble.
     * @param slot Gamepad slot index in [0, kMaxGamepads - 1].
     * @return True if the gamepad reports rumble capability; false otherwise.
     */
    DOGbool     SupportsRumble(DOGint slot) const override;

    /**
     * @brief Triggers motor rumble on the SDL gamepad in the specified slot.
     * @param slot Gamepad slot index in [0, kMaxGamepads - 1].
     * @param low Low-frequency motor intensity in [0, 1].
     * @param high High-frequency motor intensity in [0, 1].
     * @param durationMs Vibration duration in milliseconds.
     * @return True if SDL accepted the rumble command; false otherwise.
     */
    DOGbool     Rumble(DOGint slot, DOGfloat low, DOGfloat high, DOGuint durationMs) override;

    /**
     * @brief Triggers trigger-motor rumble on the SDL gamepad in the specified slot.
     * @param slot Gamepad slot index in [0, kMaxGamepads - 1].
     * @param left Left trigger intensity in [0, 1].
     * @param right Right trigger intensity in [0, 1].
     * @param durationMs Vibration duration in milliseconds.
     * @return True if SDL accepted the trigger rumble command; false otherwise.
     */
    DOGbool     RumbleTriggers(DOGint slot, DOGfloat left, DOGfloat right, DOGuint durationMs) override;

private:
    /**
     * @brief Scans currently attached SDL gamepads and opens any that are not yet assigned to a slot.
     */
    DOGvoid RescanGamepads();   // abre los mandos conectados que SDL reconozca como gamepad

    /**
     * @brief Opens an SDL gamepad by joystick instance ID and assigns it to the first available slot.
     * @param joystickId SDL joystick instance identifier.
     */
    DOGvoid OpenGamepad(DOGuint joystickId);

    /**
     * @brief Closes and clears the gamepad slot matching the given SDL joystick instance ID.
     * @param joystickId SDL joystick instance identifier.
     */
    DOGvoid CloseGamepad(DOGuint joystickId);

    SDL_Window* m_window = nullptr;
    DOGuint m_windowId = 0;
    std::array<SDL_Gamepad*, Dog::kMaxGamepads> m_pads{};
    std::function<DOGvoid(const SDL_Event&)>    m_passthrough;
};

/**
 * @brief Factory function that creates an SDL3-backed IDogInputBackend instance for the given window.
 * @param window SDL_Window pointer to attach the backend to.
 * @return Unique pointer to the created IDogInputBackend.
 */
std::unique_ptr<IDogInputBackend> CreateDogSDL3InputBackend(SDL_Window* window);
