#pragma once

// Input.h - Sistema de input del motor, independiente de GLFW/SDL (C++20).
//
//     Dog::Input input(Dog::CreateGlfwInputBackend(window));   // o un backend SDL3
//
//     while (running)
//     {
//         input.Poll();     // = NewFrame() + Update(); el backend bombea los eventos
//         ...
//     }
//
// IMPORTANTE: el backend llama a glfwPollEvents / SDL_PollEvent por ti,
// asi que no los llames tambien tu (en SDL, ver SetEventPassthrough).
// Todo se usa desde el hilo principal.

#include "IDogInputBackend.h"

#include <filesystem>
#include <functional>
#include <initializer_list>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include <memory>

#include "glm/vec2.hpp"

using namespace Dog;

class DOG_API DogInput
{
public:
    //struct Vec2 { float x = 0.0f; float y = 0.0f; };   // cambialo por el Vec2 de tu libreria matematica

    explicit DogInput(std::unique_ptr<IDogInputBackend> backend);
    ~DogInput();

    DogInput(const DogInput&) = delete;
    DogInput& operator=(const DogInput&) = delete;

    // ---- Ciclo por frame ------------------------------------------
    void NewFrame();   // limpia flags y eventos del frame anterior
    void Update();     // bombea eventos del backend, sondea gamepads y evalua acciones
    void Poll();       // NewFrame() + Update()

    // ---- Teclado --------------------------------------------------
    bool IsKeyDown(Dog::Key key) const noexcept { return m_keys.IsDown(ToIndex(key)); }
    bool IsKeyPressed(Dog::Key key) const noexcept { return m_keys.IsPressed(ToIndex(key)); }
    bool IsKeyReleased(Dog::Key key) const noexcept { return m_keys.IsReleased(ToIndex(key)); }

    // ---- Mouse ----------------------------------------------------
    bool IsMouseButtonDown(Dog::MouseButton b) const noexcept { return m_mouse.IsDown(ToIndex(b)); }
    bool IsMouseButtonPressed(Dog::MouseButton b) const noexcept { return m_mouse.IsPressed(ToIndex(b)); }
    bool IsMouseButtonReleased(Dog::MouseButton b) const noexcept { return m_mouse.IsReleased(ToIndex(b)); }

    glm::vec2 MousePosition() const noexcept { return m_mousePos; }    // pixeles, origen arriba-izquierda
    glm::vec2 MouseDelta() const noexcept { return m_mouseDelta; }  // acumulado en este frame (Y positiva hacia abajo)
    glm::vec2 MouseScroll() const noexcept { return m_scroll; }      // acumulado en este frame

    void       SetCursorMode(Dog::CursorMode mode);
    Dog::CursorMode GetCursorMode() const noexcept { return m_cursorMode; }

    // ---- Texto y eventos -----------------------------------------
    std::u32string_view         TypedText() const noexcept { return m_typedText; }  // caracteres escritos este frame
    std::span<const Dog::InputEvent> Events() const noexcept { return m_events; }     // eventos de este frame, en orden

    // ---- Gamepads (pad: 0..kMaxGamepads-1 o Dog::kAnyGamepad) ----------
    bool             IsGamepadConnected(int pad = Dog::kAnyGamepad) const noexcept;
    std::string_view GamepadName(int pad) const noexcept;
    bool             IsGamepadButtonDown(Dog::GamepadButton b, int pad = Dog::kAnyGamepad) const noexcept;
    bool             IsGamepadButtonPressed(Dog::GamepadButton b, int pad = Dog::kAnyGamepad) const noexcept;
    bool             IsGamepadButtonReleased(Dog::GamepadButton b, int pad = Dog::kAnyGamepad) const noexcept;
    float            GetGamepadAxis(Dog::GamepadAxis axis, int pad = Dog::kAnyGamepad) const noexcept;
    glm::vec2        LeftStick(int pad = Dog::kAnyGamepad) const noexcept;
    glm::vec2        RightStick(int pad = Dog::kAnyGamepad) const noexcept;

    void SetStickDeadzone(float deadzone) noexcept { m_stickDeadzone = deadzone; }    // radial, por defecto 0.20
    void SetTriggerDeadzone(float deadzone) noexcept { m_triggerDeadzone = deadzone; }  // por defecto 0.05

    // Mapeos de gamepad en formato gamecontrollerdb.txt (SDL_GameControllerDB).
    // Llamalas justo despues de crear el Input. Un archivo que no existe NO es un error.
    bool LoadGamepadMappings(const std::filesystem::path& file);

    // Intenta cargar cada archivo de la lista y devuelve cuantos se cargaron.
    // Los ultimos sobrescriben mapeos de los anteriores (mismo GUID), asi que
    // pon primero el archivo del juego y despues el del usuario:
    //   input.LoadGamepadMappingsFromPaths({ exeDir / "gamecontrollerdb.txt",
    //                                         userDir / "gamecontrollerdb.txt" });
    int  LoadGamepadMappingsFromPaths(std::initializer_list<std::filesystem::path> files);


    // ---- Acciones -------------------------------------------------
    Dog::ActionId                 CreateAction(std::string_view name);   // si ya existe, devuelve su id
    std::optional<ActionId>  FindAction(std::string_view name) const;
    void                     Bind(ActionId action, Binding binding);
    void                     ClearBindings(ActionId action);
    std::span<const Binding> GetBindings(ActionId action) const noexcept;

    bool  IsActionDown(ActionId action) const noexcept;       // |valor| >= umbral
    bool  IsActionPressed(ActionId action) const noexcept;    // paso a "down" en este frame
    bool  IsActionReleased(ActionId action) const noexcept;   // dejo de estar "down" en este frame
    float GetActionValue(ActionId action) const noexcept;     // valor con mayor magnitud entre sus bindings

    void SetActionThreshold(float threshold) noexcept { m_actionThreshold = threshold; }  // por defecto 0.5

    // Para pantallas de rebind: primer boton/tecla pulsado este frame.
    std::optional<Dog::Binding> PollAnyBinding() const;

private:
    struct BindingEval;   // definido en Input.cpp

    struct Gamepad
    {
        bool        connected = false;
        std::string name;
        Dog::detail::ButtonSet<Dog::kGamepadButtonCount> buttons;
        std::array<float, Dog::kGamepadAxisCount>   axes{};
    };

    struct ActionData
    {
        std::string          name;
        std::vector<Dog::Binding> bindings;
        float                value = 0.0f;
        bool                 down = false;
        bool                 pressed = false;
        bool                 released = false;
    };

    void Process(const Dog::InputEvent& event);
    void UpdateGamepads();
    void UpdateActions();

    BindingEval       Evaluate(const Dog::Binding& binding) const;
    glm::vec2              Stick(int pad, Dog::GamepadAxis ax, Dog::GamepadAxis ay) const noexcept;
    const ActionData* GetAction(Dog::ActionId id) const noexcept;

    std::unique_ptr<IDogInputBackend> m_backend;

    Dog::detail::ButtonSet<Dog::kKeyCount>         m_keys;
    Dog::detail::ButtonSet<Dog::kMouseButtonCount> m_mouse;

    glm::vec2  m_mousePos;
    glm::vec2  m_mouseDelta;
    glm::vec2  m_scroll;
    Dog::CursorMode m_cursorMode = Dog::CursorMode::Normal;

    std::u32string          m_typedText;
    std::vector<Dog::InputEvent> m_events;    // eventos del frame (los que ve el juego)
    std::vector<Dog::InputEvent> m_pending;   // buffer temporal que llena el backend

    std::array<Gamepad, Dog::kMaxGamepads> m_gamepads;
    float m_stickDeadzone = 0.20f;
    float m_triggerDeadzone = 0.05f;

    std::vector<ActionData> m_actions;
    std::unordered_map<std::string, Dog::ActionId, Dog::detail::StringHash, std::equal_to<>> m_actionLookup;
    float m_actionThreshold = 0.5f;
};
