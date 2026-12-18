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

/**
* @brief Manages input state and events for keyboard, mouse, and gamepads, independent of the underlying windowing library.
* 
* @author Claude
* @version 1.0
*/
class DOG_API DogInput
{
public:
    /**
     * @brief Constructs the input manager with the given platform backend.
     * @param backend Non-null ownership pointer to the input backend implementation.
     */
    explicit DogInput(std::unique_ptr<IDogInputBackend> backend);

    /**
     * @brief Destructor. Releases the owned input backend and input state.
     */
    ~DogInput();

    DogInput(const DogInput&) = delete;
    DogInput& operator=(const DogInput&) = delete;

    // ---- Ciclo por frame ------------------------------------------
    /**
     * @brief Clears per-frame edge flags, deltas, typed text, and events from the previous frame.
     */
    DOGvoid NewFrame();

    /**
     * @brief Pumps pending backend events, polls connected gamepads, and evaluates all bound actions.
     */
    DOGvoid Update();

    /**
     * @brief Advances input state for the current frame by calling NewFrame() followed by Update().
     */
    DOGvoid Poll();

    // ---- Teclado --------------------------------------------------
    /**
     * @brief Checks whether the specified keyboard key is currently held down.
     * @param key Physical key to query.
     * @return True if the key is currently down; false otherwise.
     */
    DOGbool IsKeyDown(Dog::Key key) const noexcept { return m_keys.IsDown(ToIndex(key)); }

    /**
     * @brief Checks whether the specified keyboard key was pressed during this frame.
     * @param key Physical key to query.
     * @return True if the key transitioned to down this frame; false otherwise.
     */
    DOGbool IsKeyPressed(Dog::Key key) const noexcept { return m_keys.IsPressed(ToIndex(key)); }

    /**
     * @brief Checks whether the specified keyboard key was released during this frame.
     * @param key Physical key to query.
     * @return True if the key transitioned to up this frame; false otherwise.
     */
    DOGbool IsKeyReleased(Dog::Key key) const noexcept { return m_keys.IsReleased(ToIndex(key)); }

    // ---- Mouse ----------------------------------------------------
    /**
     * @brief Checks whether the specified mouse button is currently held down.
     * @param b Mouse button to query.
     * @return True if the button is currently down; false otherwise.
     */
    DOGbool IsMouseButtonDown(Dog::MouseButton b) const noexcept { return m_mouse.IsDown(ToIndex(b)); }

    /**
     * @brief Checks whether the specified mouse button was pressed during this frame.
     * @param b Mouse button to query.
     * @return True if the button transitioned to down this frame; false otherwise.
     */
    DOGbool IsMouseButtonPressed(Dog::MouseButton b) const noexcept { return m_mouse.IsPressed(ToIndex(b)); }

    /**
     * @brief Checks whether the specified mouse button was released during this frame.
     * @param b Mouse button to query.
     * @return True if the button transitioned to up this frame; false otherwise.
     */
    DOGbool IsMouseButtonReleased(Dog::MouseButton b) const noexcept { return m_mouse.IsReleased(ToIndex(b)); }

    /**
     * @brief Returns the current mouse cursor position in window pixel coordinates (top-left origin).
     * @return 2D vector containing the cursor (x, y) position in pixels.
     */
    glm::vec2 MousePosition() const noexcept { return m_mousePos; }

    /**
     * @brief Returns the accumulated mouse movement delta for the current frame (positive Y downward).
     * @return 2D vector containing the frame's mouse displacement (dx, dy) in pixels.
     */
    glm::vec2 MouseDelta() const noexcept { return m_mouseDelta; }

    /**
     * @brief Returns the accumulated mouse wheel scroll delta for the current frame.
     * @return 2D vector containing horizontal and vertical scroll offsets.
     */
    glm::vec2 MouseScroll() const noexcept { return m_scroll; }

    /**
     * @brief Sets the cursor visibility and capture behavior on the active backend.
     * @param mode Target cursor mode (Normal, Hidden, or Locked).
     */
    DOGvoid         SetCursorMode(Dog::CursorMode mode);

    /**
     * @brief Returns the currently active cursor mode.
     * @return Active CursorMode value.
     */
    Dog::CursorMode GetCursorMode() const noexcept { return m_cursorMode; }

    // ---- Texto y eventos -----------------------------------------
    /**
     * @brief Returns the Unicode codepoints typed during the current frame.
     * @return Read-only view of the UTF-32 characters received this frame.
     */
    std::u32string_view              TypedText() const noexcept { return m_typedText; }

    /**
     * @brief Returns all normalized input events recorded during the current frame in chronological order.
     * @return Span of InputEvent items for this frame.
     */
    std::span<const Dog::InputEvent> Events() const noexcept { return m_events; }

    // ---- Gamepads (pad: 0..kMaxGamepads-1 o Dog::kAnyGamepad) ----------
    /**
     * @brief Checks whether a gamepad is connected in the given slot or in any slot.
     * @param pad Gamepad slot index (0..kMaxGamepads-1) or Dog::kAnyGamepad.
     * @return True if at least one matching gamepad is connected; false otherwise.
     */
    DOGbool          IsGamepadConnected(DOGint pad = Dog::kAnyGamepad) const noexcept;

    /**
     * @brief Returns the name of the first connected gamepad matching the specified slot.
     * @param pad Gamepad slot index (0..kMaxGamepads-1) or Dog::kAnyGamepad.
     * @return View of the gamepad name, or an empty view if not connected.
     */
    std::string_view GamepadName(DOGint pad) const noexcept;

    /**
     * @brief Checks whether a gamepad button is currently held down.
     * @param b Gamepad button to query.
     * @param pad Gamepad slot index (0..kMaxGamepads-1) or Dog::kAnyGamepad.
     * @return True if the button is held down on a matching gamepad; false otherwise.
     */
    DOGbool          IsGamepadButtonDown(Dog::GamepadButton b, DOGint pad = Dog::kAnyGamepad) const noexcept;

    /**
     * @brief Checks whether a gamepad button was pressed during the current frame.
     * @param b Gamepad button to query.
     * @param pad Gamepad slot index (0..kMaxGamepads-1) or Dog::kAnyGamepad.
     * @return True if the button was pressed this frame on a matching gamepad; false otherwise.
     */
    DOGbool          IsGamepadButtonPressed(Dog::GamepadButton b, DOGint pad = Dog::kAnyGamepad) const noexcept;

    /**
     * @brief Checks whether a gamepad button was released during the current frame.
     * @param b Gamepad button to query.
     * @param pad Gamepad slot index (0..kMaxGamepads-1) or Dog::kAnyGamepad.
     * @return True if the button was released this frame on a matching gamepad; false otherwise.
     */
    DOGbool          IsGamepadButtonReleased(Dog::GamepadButton b, DOGint pad = Dog::kAnyGamepad) const noexcept;

    /**
     * @brief Returns the deadzone-adjusted value of a gamepad axis.
     * @param axis Gamepad axis to query.
     * @param pad Gamepad slot index (0..kMaxGamepads-1) or Dog::kAnyGamepad.
     * @return Axis value in [-1, 1] for sticks or [0, 1] for triggers (strongest magnitude if kAnyGamepad).
     */
    DOGfloat         GetGamepadAxis(Dog::GamepadAxis axis, DOGint pad = Dog::kAnyGamepad) const noexcept;

    /**
     * @brief Returns the 2D vector of the gamepad's left analog stick with radial deadzone applied.
     * @param pad Gamepad slot index (0..kMaxGamepads-1) or Dog::kAnyGamepad.
     * @return 2D stick vector with X in [-1, 1] and Y in [-1, 1] (up is positive).
     */
    glm::vec2        LeftStick(DOGint pad = Dog::kAnyGamepad) const noexcept;

    /**
     * @brief Returns the 2D vector of the gamepad's right analog stick with radial deadzone applied.
     * @param pad Gamepad slot index (0..kMaxGamepads-1) or Dog::kAnyGamepad.
     * @return 2D stick vector with X in [-1, 1] and Y in [-1, 1] (up is positive).
     */
    glm::vec2        RightStick(DOGint pad = Dog::kAnyGamepad) const noexcept;

    /**
     * @brief Sets the radial deadzone threshold for analog thumbsticks (default 0.20).
     * @param deadzone Normalized deadzone radius in [0, 1).
     */
    DOGvoid SetStickDeadzone(DOGfloat deadzone) noexcept { m_stickDeadzone = deadzone; }

    /**
     * @brief Sets the deadzone threshold for analog triggers (default 0.05).
     * @param deadzone Normalized trigger deadzone threshold in [0, 1].
     */
    DOGvoid SetTriggerDeadzone(DOGfloat deadzone) noexcept { m_triggerDeadzone = deadzone; }

    // Mapeos de gamepad en formato gamecontrollerdb.txt (SDL_GameControllerDB).
    // Llamalas justo despues de crear el Input. Un archivo que no existe NO es un error.
    /**
     * @brief Loads gamepad mappings from a gamecontrollerdb.txt formatted file.
     * @param file Path to the mapping database file.
     * @return True if mappings were loaded successfully; false if the file does not exist or failed to load.
     */
    DOGbool LoadGamepadMappings(const std::filesystem::path& file);

    // Intenta cargar cada archivo de la lista y devuelve cuantos se cargaron.
    // Los ultimos sobrescriben mapeos de los anteriores (mismo GUID), asi que
    // pon primero el archivo del juego y despues el del usuario:
    //   input.LoadGamepadMappingsFromPaths({ exeDir / "gamecontrollerdb.txt",
    //                                         userDir / "gamecontrollerdb.txt" });
    /**
     * @brief Attempts to load gamepad mappings from an ordered list of files, returning how many succeeded.
     * @param files Initializer list of file paths loaded in order (later entries override earlier ones).
     * @return Number of files that were successfully loaded.
     */
    DOGint  LoadGamepadMappingsFromPaths(std::initializer_list<std::filesystem::path> files);

    // ---- Vibracion --------------------------------------------------
    // Intensidades 0..1; durationMs = 0 detiene la vibracion. Devuelve true si al menos
    // un mando la acepto (con el backend GLFW siempre devuelve false).
    /**
     * @brief Checks whether at least one matching connected gamepad supports rumble feedback.
     * @param pad Gamepad slot index (0..kMaxGamepads-1) or Dog::kAnyGamepad.
     * @return True if a matching connected gamepad supports rumble; false otherwise.
     */
    DOGbool GamepadSupportsRumble(DOGint pad = kAnyGamepad) const;

    /**
     * @brief Starts or stops motor rumble on one or all connected gamepads, scaled by global rumble intensity.
     * @param pad Gamepad slot index (0..kMaxGamepads-1) or Dog::kAnyGamepad.
     * @param lowFrequency Low-frequency motor intensity in [0, 1].
     * @param highFrequency High-frequency motor intensity in [0, 1].
     * @param durationMs Vibration duration in milliseconds (0 stops vibration).
     * @return True if at least one gamepad accepted the rumble request; false otherwise.
     */
    DOGbool SetGamepadRumble(DOGint pad, DOGfloat lowFrequency, DOGfloat highFrequency, DOGuint durationMs);

    /**
     * @brief Starts or stops trigger rumble on one or all connected gamepads, scaled by global rumble intensity.
     * @param pad Gamepad slot index (0..kMaxGamepads-1) or Dog::kAnyGamepad.
     * @param left Left trigger intensity in [0, 1].
     * @param right Right trigger intensity in [0, 1].
     * @param durationMs Vibration duration in milliseconds (0 stops vibration).
     * @return True if at least one gamepad accepted the trigger rumble request; false otherwise.
     */
    DOGbool SetGamepadTriggerRumble(DOGint pad, DOGfloat left, DOGfloat right, DOGuint durationMs);

    /**
     * @brief Stops both motor and trigger rumble on one or all connected gamepads.
     * @param pad Gamepad slot index (0..kMaxGamepads-1) or Dog::kAnyGamepad.
     */
    DOGvoid StopGamepadRumble(DOGint pad = kAnyGamepad);

    // Escala global (opcion de accesibilidad): 0 = sin vibracion, 1 = normal.
    // Se aplica a las llamadas posteriores, no a una vibracion ya en curso.
    /**
     * @brief Sets the global accessibility scale factor applied to subsequent rumble calls.
     * @param intensity Global intensity multiplier clamped to [0, 1].
     */
    DOGvoid  SetRumbleIntensity(DOGfloat intensity) noexcept;

    /**
     * @brief Returns the current global rumble intensity scale factor.
     * @return Intensity multiplier in [0, 1].
     */
    DOGfloat GetRumbleIntensity() const noexcept { return m_rumbleIntensity; }

    // ---- Acciones -------------------------------------------------
    /**
     * @brief Creates a named input action or returns the existing ActionId if already registered.
     * @param name Unique name identifying the action.
     * @return ActionId associated with the given name.
     */
    Dog::ActionId            CreateAction(std::string_view name);

    /**
     * @brief Looks up a registered action by name.
     * @param name Name of the action to find.
     * @return ActionId if found; std::nullopt otherwise.
     */
    std::optional<ActionId>  FindAction(std::string_view name) const;

    /**
     * @brief Attaches a physical input binding to an existing action.
     * @param action Target ActionId.
     * @param binding Input binding to add to the action.
     */
    DOGvoid                  Bind(ActionId action, Binding binding);

    /**
     * @brief Removes all bindings associated with the specified action.
     * @param action Target ActionId whose bindings will be cleared.
     */
    DOGvoid                  ClearBindings(ActionId action);

    /**
     * @brief Returns a read-only view of all bindings attached to an action.
     * @param action Target ActionId to inspect.
     * @return Span of Binding items, or an empty span if the ActionId is invalid.
     */
    std::span<const Binding> GetBindings(ActionId action) const noexcept;

    /**
     * @brief Checks whether an action is currently active (|value| >= threshold).
     * @param action ActionId to query.
     * @return True if the action is down; false otherwise.
     */
    DOGbool  IsActionDown(ActionId action) const noexcept;

    /**
     * @brief Checks whether an action transitioned to active during the current frame.
     * @param action ActionId to query.
     * @return True if the action was pressed this frame; false otherwise.
     */
    DOGbool  IsActionPressed(ActionId action) const noexcept;

    /**
     * @brief Checks whether an action transitioned to inactive during the current frame.
     * @param action ActionId to query.
     * @return True if the action was released this frame; false otherwise.
     */
    DOGbool  IsActionReleased(ActionId action) const noexcept;

    /**
     * @brief Returns the evaluated analog value of an action (the binding with largest magnitude).
     * @param action ActionId to query.
     * @return Action value, or 0.0f if the ActionId is invalid.
     */
    DOGfloat GetActionValue(ActionId action) const noexcept;

    /**
     * @brief Sets the magnitude threshold at which an analog action is considered "down" (default 0.5).
     * @param threshold Activation threshold value.
     */
    DOGvoid SetActionThreshold(DOGfloat threshold) noexcept { m_actionThreshold = threshold; }

    // Para pantallas de rebind: primer boton/tecla pulsado este frame.
    /**
     * @brief Returns the first keyboard key, mouse button, or gamepad button pressed this frame for rebinding UI.
     * @return Detected Binding if any button or key was pressed this frame; std::nullopt otherwise.
     */
    std::optional<Dog::Binding> PollAnyBinding() const;

private:
    struct BindingEval;   // definido en Input.cpp

    struct Gamepad
    {
        DOGbool     connected = false;
        std::string name;
        Dog::detail::ButtonSet<Dog::kGamepadButtonCount> buttons;
        std::array<DOGfloat, Dog::kGamepadAxisCount>     axes{};
    };

    struct ActionData
    {
        std::string               name;
        std::vector<Dog::Binding> bindings;
        DOGfloat                  value = 0.0f;
        DOGbool                   down = false;
        DOGbool                   pressed = false;
        DOGbool                   released = false;
    };

    /**
     * @brief Processes a single normalized InputEvent and updates device state.
     * @param event Normalized event emitted by the backend.
     */
    DOGvoid Process(const Dog::InputEvent& event);

    /**
     * @brief Polls all gamepad slots from the backend, emits connection events, and applies deadzones.
     */
    DOGvoid UpdateGamepads();

    /**
     * @brief Evaluates all bindings for every registered action and updates their frame states.
     */
    DOGvoid UpdateActions();

    /**
     * @brief Evaluates a single input binding against the current device state.
     * @param binding Binding variant to evaluate.
     * @return Evaluation result containing analog value and edge flags.
     */
    BindingEval       Evaluate(const Dog::Binding& binding) const;

    /**
     * @brief Computes a 2D analog stick vector from two gamepad axes for the specified pad or any pad.
     * @param pad Gamepad slot index or Dog::kAnyGamepad.
     * @param ax Horizontal axis enum.
     * @param ay Vertical axis enum.
     * @return 2D vector of the strongest stick matching the slot query.
     */
    glm::vec2         Stick(DOGint pad, Dog::GamepadAxis ax, Dog::GamepadAxis ay) const noexcept;

    /**
     * @brief Retrieves a read-only pointer to the ActionData for a given ActionId.
     * @param id ActionId to look up.
     * @return Pointer to ActionData if id is in range; nullptr otherwise.
     */
    const ActionData* GetAction(Dog::ActionId id) const noexcept;

    std::unique_ptr<IDogInputBackend> m_backend;

    Dog::detail::ButtonSet<Dog::kKeyCount>         m_keys;
    Dog::detail::ButtonSet<Dog::kMouseButtonCount> m_mouse;

    glm::vec2       m_mousePos;
    glm::vec2       m_mouseDelta;
    glm::vec2       m_scroll;
    Dog::CursorMode m_cursorMode = Dog::CursorMode::Normal;

    std::u32string               m_typedText;
    std::vector<Dog::InputEvent> m_events;    // eventos del frame (los que ve el juego)
    std::vector<Dog::InputEvent> m_pending;   // buffer temporal que llena el backend

    std::array<Gamepad, Dog::kMaxGamepads> m_gamepads;
    DOGfloat m_stickDeadzone = 0.20f;
    DOGfloat m_triggerDeadzone = 0.05f;
    DOGfloat m_rumbleIntensity = 1.0f;

    std::vector<ActionData> m_actions;
    std::unordered_map<std::string, Dog::ActionId, Dog::detail::StringHash, std::equal_to<>> m_actionLookup;
    DOGfloat m_actionThreshold = 0.5f;
};
