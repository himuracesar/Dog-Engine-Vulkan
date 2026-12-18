#include <Core/DogEnginePCH.h>

#include "Input/DogInput.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace Dog
{
    namespace
    {
        template <class... Ts> struct Overloaded : Ts... { using Ts::operator()...; };
        template <class... Ts> Overloaded(Ts...) -> Overloaded<Ts...>;

        // Rango [first, last) de slots de gamepad a inspeccionar
        /**
         * @brief Resolves a pad parameter into a half-open range [first, last) of gamepad slot indices.
         * @param pad Specific slot index or Dog::kAnyGamepad for all slots.
         * @return Pair [first, last) of slot indices to iterate over.
         */
        std::pair<DOGint, DOGint> PadRange(DOGint pad) noexcept
        {
            if (pad == kAnyGamepad)             return { 0, kMaxGamepads };
            if (pad >= 0 && pad < kMaxGamepads) return { pad, pad + 1 };
            return { 0, 0 };
        }
    } // namespace
} // namespace Dog

struct DogInput::BindingEval
{
    DOGfloat value = 0.0f;
    DOGbool  pressed = false;
    DOGbool  released = false;
};

// ------------------------------------------------------------------
// Ciclo de vida
// ------------------------------------------------------------------
/**
 * @brief Constructs the input manager with the given backend and queries the initial mouse position.
 * @param backend Non-null ownership pointer to the input backend.
 */
DogInput::DogInput(std::unique_ptr<IDogInputBackend> backend)
    : m_backend(std::move(backend))
{
    if (!m_backend)
        throw std::invalid_argument("Dog::Input: el backend no puede ser nulo");

    DOGdouble x = 0.0, y = 0.0;
    m_backend->QueryMousePosition(x, y);
    m_mousePos = { static_cast<DOGfloat>(x), static_cast<DOGfloat>(y) };
}

/**
 * @brief Destructor. Releases the input manager and its backend.
 */
DogInput::~DogInput() = default;

/**
 * @brief Clears per-frame edge flags, mouse/scroll deltas, typed text, and recorded events.
 */
DOGvoid DogInput::NewFrame()
{
    m_keys.NewFrame();
    m_mouse.NewFrame();
    for (Gamepad& pad : m_gamepads) pad.buttons.NewFrame();

    m_mouseDelta = {};
    m_scroll = {};
    m_typedText.clear();
    m_events.clear();
}

/**
 * @brief Pumps pending backend events, processes them, updates gamepad states, and evaluates actions.
 */
DOGvoid DogInput::Update()
{
    m_pending.clear();
    m_backend->PumpEvents(m_pending);
    for (const InputEvent& event : m_pending)
        Process(event);

    UpdateGamepads();
    UpdateActions();
}

/**
 * @brief Executes a full frame input step by calling NewFrame() followed by Update().
 */
DOGvoid DogInput::Poll()
{
    NewFrame();
    Update();
}

/**
 * @brief Dispatches a single normalized InputEvent to update keyboard, mouse, text, and focus state.
 * @param event Normalized input event to process and append to the frame's event list.
 */
DOGvoid DogInput::Process(const InputEvent& event)
{
    std::visit(Overloaded{
        [this](const KeyEvent& e)
        {
            if (e.key == Key::Unknown) return;
            if (e.action == KeyAction::Press)        m_keys.Press(ToIndex(e.key));
            else if (e.action == KeyAction::Release) m_keys.Release(ToIndex(e.key));
        },
        [this](const MouseButtonEvent& e)
        {
            if (e.action == KeyAction::Press)        m_mouse.Press(ToIndex(e.button));
            else if (e.action == KeyAction::Release) m_mouse.Release(ToIndex(e.button));
        },
        [this](const MouseMoveEvent& e)
        {
            m_mousePos = { static_cast<DOGfloat>(e.x), static_cast<DOGfloat>(e.y) };
            m_mouseDelta.x += static_cast<DOGfloat>(e.dx);
            m_mouseDelta.y += static_cast<DOGfloat>(e.dy);
        },
        [this](const ScrollEvent& e)
        {
            m_scroll.x += static_cast<DOGfloat>(e.dx);
            m_scroll.y += static_cast<DOGfloat>(e.dy);
        },
        [this](const CharEvent& e)
        {
            m_typedText.push_back(e.codepoint);
        },
        [](const GamepadEvent&) {},
        [this](const FocusEvent& e)
        {
            if (!e.focused)
            {
                // Evita teclas "pegadas" si se sueltan mientras la ventana no tiene el foco
                m_keys.ReleaseAll();
                m_mouse.ReleaseAll();
            }
        }
        }, event);

    m_events.push_back(event);
}

/**
 * @brief Forwards the cursor mode change to the backend and caches the active mode.
 * @param mode Target cursor mode (Normal, Hidden, or Locked).
 */
DOGvoid DogInput::SetCursorMode(CursorMode mode)
{
    m_backend->SetCursorMode(mode);
    m_cursorMode = mode;
}

/**
 * @brief Loads gamepad mappings from a gamecontrollerdb.txt formatted file via the backend.
 * @param file Path to the mappings file.
 * @return True if the mappings were loaded; false otherwise.
 */
DOGbool DogInput::LoadGamepadMappings(const std::filesystem::path& file)
{
    return m_backend->LoadGamepadMappings(file);
}

/**
 * @brief Loads gamepad mappings from a sequence of file paths and counts successful loads.
 * @param files Initializer list of mapping file paths in override order.
 * @return Total number of files successfully loaded.
 */
DOGint DogInput::LoadGamepadMappingsFromPaths(std::initializer_list<std::filesystem::path> files)
{
    DOGint loaded = 0;
    for (const std::filesystem::path& file : files)
        if (m_backend->LoadGamepadMappings(file)) ++loaded;

    return loaded;
}

// ------------------------------------------------------------------
// Vibracion
// ------------------------------------------------------------------
/**
 * @brief Sets the global rumble intensity scale factor, clamped to [0, 1].
 * @param intensity Global accessibility multiplier for future rumble calls.
 */
DOGvoid DogInput::SetRumbleIntensity(DOGfloat intensity) noexcept
{
    m_rumbleIntensity = std::clamp(intensity, 0.0f, 1.0f);
}

/**
 * @brief Checks whether at least one matching connected gamepad supports rumble feedback.
 * @param pad Gamepad slot index or Dog::kAnyGamepad.
 * @return True if rumble is supported on a matching connected gamepad; false otherwise.
 */
DOGbool DogInput::GamepadSupportsRumble(DOGint pad) const
{
    const std::pair<DOGint, DOGint> range = PadRange(pad);
    for (DOGint i = range.first; i < range.second; ++i)
        if (m_gamepads[i].connected && m_backend->SupportsRumble(i)) return true;
    return false;
}

/**
 * @brief Triggers motor rumble on matching connected gamepads, scaled by global rumble intensity.
 * @param pad Gamepad slot index or Dog::kAnyGamepad.
 * @param lowFrequency Low-frequency motor intensity in [0, 1].
 * @param highFrequency High-frequency motor intensity in [0, 1].
 * @param durationMs Vibration duration in milliseconds (0 stops vibration).
 * @return True if at least one gamepad accepted the rumble command; false otherwise.
 */
DOGbool DogInput::SetGamepadRumble(DOGint pad, DOGfloat lowFrequency, DOGfloat highFrequency, DOGuint durationMs)
{
    const DOGfloat low = std::clamp(lowFrequency, 0.0f, 1.0f) * m_rumbleIntensity;
    const DOGfloat high = std::clamp(highFrequency, 0.0f, 1.0f) * m_rumbleIntensity;

    DOGbool accepted = false;
    const std::pair<DOGint, DOGint> range = PadRange(pad);
    for (DOGint i = range.first; i < range.second; ++i)
        if (m_gamepads[i].connected)
            accepted = m_backend->Rumble(i, low, high, durationMs) || accepted;
    return accepted;
}

/**
 * @brief Triggers trigger-motor rumble on matching connected gamepads, scaled by global rumble intensity.
 * @param pad Gamepad slot index or Dog::kAnyGamepad.
 * @param left Left trigger motor intensity in [0, 1].
 * @param right Right trigger motor intensity in [0, 1].
 * @param durationMs Vibration duration in milliseconds (0 stops vibration).
 * @return True if at least one gamepad accepted the trigger rumble command; false otherwise.
 */
DOGbool DogInput::SetGamepadTriggerRumble(DOGint pad, DOGfloat left, DOGfloat right, DOGuint durationMs)
{
    const DOGfloat l = std::clamp(left, 0.0f, 1.0f) * m_rumbleIntensity;
    const DOGfloat r = std::clamp(right, 0.0f, 1.0f) * m_rumbleIntensity;

    DOGbool accepted = false;
    const std::pair<DOGint, DOGint> range = PadRange(pad);
    for (DOGint i = range.first; i < range.second; ++i)
        if (m_gamepads[i].connected)
            accepted = m_backend->RumbleTriggers(i, l, r, durationMs) || accepted;
    return accepted;
}

/**
 * @brief Stops motor and trigger rumble on all matching connected gamepads.
 * @param pad Gamepad slot index or Dog::kAnyGamepad.
 */
DOGvoid DogInput::StopGamepadRumble(DOGint pad)
{
    const std::pair<DOGint, DOGint> range = PadRange(pad);
    for (DOGint i = range.first; i < range.second; ++i)
    {
        if (!m_gamepads[i].connected) continue;
        m_backend->Rumble(i, 0.0f, 0.0f, 0);
        m_backend->RumbleTriggers(i, 0.0f, 0.0f, 0);
    }
}

// ------------------------------------------------------------------
// Gamepads
// ------------------------------------------------------------------
/**
 * @brief Polls each gamepad slot from the backend, updates connection state, and applies stick/trigger deadzones.
 */
DOGvoid DogInput::UpdateGamepads()
{
    for (DOGint i = 0; i < kMaxGamepads; ++i)
    {
        Gamepad& pad = m_gamepads[i];

        GamepadRawState raw;
        const DOGbool present = m_backend->ReadGamepad(i, raw);

        if (present != pad.connected)
        {
            pad.connected = present;
            if (present)
            {
                pad.name = m_backend->GamepadName(i);
                if (pad.name.empty()) pad.name = "Gamepad";
            }
            else
            {
                pad.buttons.ReleaseAll();
                pad.axes.fill(0.0f);
                pad.name.clear();
            }
            m_events.emplace_back(GamepadEvent{ i, present });
        }

        if (!present) continue;

        for (DOGint b = 0; b < static_cast<DOGint>(kGamepadButtonCount); ++b)
        {
            if (raw.buttons[b]) pad.buttons.Press(b);
            else                pad.buttons.Release(b);
        }

        // Sticks: deadzone radial con reescalado
        const auto processStick = [&](GamepadAxis axisX, GamepadAxis axisY)
            {
                const DOGint ix = ToIndex(axisX);
                const DOGint iy = ToIndex(axisY);
                DOGfloat x = raw.axes[ix];
                DOGfloat y = raw.axes[iy];
                const DOGfloat magnitude = std::sqrt(x * x + y * y);

                if (magnitude < m_stickDeadzone)
                {
                    x = 0.0f;
                    y = 0.0f;
                }
                else
                {
                    const DOGfloat scaled = std::min((magnitude - m_stickDeadzone) / (1.0f - m_stickDeadzone), 1.0f);
                    x = x / magnitude * scaled;
                    y = y / magnitude * scaled;
                }
                pad.axes[ix] = x;
                pad.axes[iy] = y;
            };
        processStick(GamepadAxis::LeftX, GamepadAxis::LeftY);
        processStick(GamepadAxis::RightX, GamepadAxis::RightY);

        const auto processTrigger = [&](GamepadAxis axis)
            {
                const DOGint i2 = ToIndex(axis);
                const DOGfloat v = std::clamp(raw.axes[i2], 0.0f, 1.0f);
                pad.axes[i2] = v < m_triggerDeadzone ? 0.0f : v;
            };
        processTrigger(GamepadAxis::LeftTrigger);
        processTrigger(GamepadAxis::RightTrigger);
    }
}

/**
 * @brief Checks whether a gamepad is connected in the specified slot or any slot.
 * @param pad Gamepad slot index or Dog::kAnyGamepad.
 * @return True if at least one matching gamepad is connected; false otherwise.
 */
DOGbool DogInput::IsGamepadConnected(DOGint pad) const noexcept
{
    const std::pair<DOGint, DOGint> range = PadRange(pad);
    for (DOGint i = range.first; i < range.second; ++i)
        if (m_gamepads[i].connected) return true;
    return false;
}

/**
 * @brief Returns the name of the first connected gamepad matching the given slot query.
 * @param pad Gamepad slot index or Dog::kAnyGamepad.
 * @return View of the gamepad's name, or an empty view if none is connected.
 */
std::string_view DogInput::GamepadName(DOGint pad) const noexcept
{
    const std::pair<DOGint, DOGint> range = PadRange(pad);
    for (DOGint i = range.first; i < range.second; ++i)
        if (m_gamepads[i].connected) return m_gamepads[i].name;
    return {};
}

/**
 * @brief Checks whether a gamepad button is currently held down on a matching gamepad.
 * @param b Gamepad button to query.
 * @param pad Gamepad slot index or Dog::kAnyGamepad.
 * @return True if the button is held down; false otherwise.
 */
DOGbool DogInput::IsGamepadButtonDown(GamepadButton b, DOGint pad) const noexcept
{
    const std::pair<DOGint, DOGint> range = PadRange(pad);
    for (DOGint i = range.first; i < range.second; ++i)
        if (m_gamepads[i].buttons.IsDown(ToIndex(b))) return true;
    return false;
}

/**
 * @brief Checks whether a gamepad button was pressed this frame on a matching gamepad.
 * @param b Gamepad button to query.
 * @param pad Gamepad slot index or Dog::kAnyGamepad.
 * @return True if the button was pressed this frame; false otherwise.
 */
DOGbool DogInput::IsGamepadButtonPressed(GamepadButton b, DOGint pad) const noexcept
{
    const std::pair<DOGint, DOGint> range = PadRange(pad);
    for (DOGint i = range.first; i < range.second; ++i)
        if (m_gamepads[i].buttons.IsPressed(ToIndex(b))) return true;
    return false;
}

/**
 * @brief Checks whether a gamepad button was released this frame on a matching gamepad.
 * @param b Gamepad button to query.
 * @param pad Gamepad slot index or Dog::kAnyGamepad.
 * @return True if the button was released this frame; false otherwise.
 */
DOGbool DogInput::IsGamepadButtonReleased(GamepadButton b, DOGint pad) const noexcept
{
    const std::pair<DOGint, DOGint> range = PadRange(pad);
    for (DOGint i = range.first; i < range.second; ++i)
        if (m_gamepads[i].buttons.IsReleased(ToIndex(b))) return true;
    return false;
}

/**
 * @brief Returns the deadzone-adjusted axis value with the largest magnitude across matching gamepads.
 * @param axis Gamepad axis to query.
 * @param pad Gamepad slot index or Dog::kAnyGamepad.
 * @return Axis value in [-1, 1] for sticks or [0, 1] for triggers.
 */
DOGfloat DogInput::GetGamepadAxis(GamepadAxis axis, DOGint pad) const noexcept
{
    DOGfloat best = 0.0f;
    const std::pair<DOGint, DOGint> range = PadRange(pad);
    for (DOGint i = range.first; i < range.second; ++i)
    {
        const DOGfloat v = m_gamepads[i].axes[static_cast<DOGsize>(ToIndex(axis))];
        if (std::abs(v) > std::abs(best)) best = v;
    }
    return best;
}

/**
 * @brief Computes the 2D stick vector from a pair of gamepad axes, picking the strongest stick if kAnyGamepad.
 * @param pad Gamepad slot index or Dog::kAnyGamepad.
 * @param ax Horizontal axis enum.
 * @param ay Vertical axis enum.
 * @return 2D stick vector (x, y) from a single matching gamepad.
 */
glm::vec2 DogInput::Stick(DOGint pad, GamepadAxis ax, GamepadAxis ay) const noexcept
{
    // Con kAnyGamepad se toma el stick de mayor magnitud (x e y siempre del mismo mando)
    glm::vec2 best{};
    DOGfloat  bestMagnitude = 0.0f;
    const std::pair<DOGint, DOGint> range = PadRange(pad);
    for (DOGint i = range.first; i < range.second; ++i)
    {
        const DOGfloat x = m_gamepads[i].axes[static_cast<DOGsize>(ToIndex(ax))];
        const DOGfloat y = m_gamepads[i].axes[static_cast<DOGsize>(ToIndex(ay))];
        const DOGfloat m = x * x + y * y;
        if (m > bestMagnitude)
        {
            bestMagnitude = m;
            best = { x, y };
        }
    }
    return best;
}

/**
 * @brief Returns the deadzone-adjusted 2D vector for the left analog stick.
 * @param pad Gamepad slot index or Dog::kAnyGamepad.
 * @return 2D left stick vector.
 */
glm::vec2 DogInput::LeftStick(DOGint pad) const noexcept { return Stick(pad, GamepadAxis::LeftX, GamepadAxis::LeftY); }

/**
 * @brief Returns the deadzone-adjusted 2D vector for the right analog stick.
 * @param pad Gamepad slot index or Dog::kAnyGamepad.
 * @return 2D right stick vector.
 */
glm::vec2 DogInput::RightStick(DOGint pad) const noexcept { return Stick(pad, GamepadAxis::RightX, GamepadAxis::RightY); }

// ------------------------------------------------------------------
// Acciones
// ------------------------------------------------------------------
/**
 * @brief Creates a new named action or returns its existing ActionId if already registered.
 * @param name Unique action name.
 * @return ActionId assigned to the action.
 */
ActionId DogInput::CreateAction(std::string_view name)
{
    const std::unordered_map<std::string, ActionId, detail::StringHash, std::equal_to<>>::const_iterator it = m_actionLookup.find(name);
    if (it != m_actionLookup.end())
        return it->second;

    const ActionId id = static_cast<ActionId>(m_actions.size());
    m_actions.push_back(ActionData{ std::string(name) });
    m_actionLookup.emplace(std::string(name), id);
    return id;
}

/**
 * @brief Searches for a registered action by name.
 * @param name Name of the action to find.
 * @return ActionId if found; std::nullopt otherwise.
 */
std::optional<ActionId> DogInput::FindAction(std::string_view name) const
{
    const std::unordered_map<std::string, ActionId, detail::StringHash, std::equal_to<>>::const_iterator it = m_actionLookup.find(name);
    if (it != m_actionLookup.end())
        return it->second;
    return std::nullopt;
}

/**
 * @brief Looks up the internal ActionData pointer for a given ActionId.
 * @param id ActionId to retrieve.
 * @return Const pointer to ActionData if valid; nullptr otherwise.
 */
const DogInput::ActionData* DogInput::GetAction(ActionId id) const noexcept
{
    return id < m_actions.size() ? &m_actions[id] : nullptr;
}

/**
 * @brief Appends a physical binding to the specified action if the ActionId is valid.
 * @param action Target ActionId.
 * @param binding Input binding to associate with the action.
 */
DOGvoid DogInput::Bind(ActionId action, Binding binding)
{
    if (action < m_actions.size())
        m_actions[action].bindings.push_back(std::move(binding));
}

/**
 * @brief Removes all input bindings from the specified action.
 * @param action Target ActionId to clear.
 */
DOGvoid DogInput::ClearBindings(ActionId action)
{
    if (action < m_actions.size())
        m_actions[action].bindings.clear();
}

/**
 * @brief Returns a read-only span of all bindings associated with the given action.
 * @param action Target ActionId.
 * @return Span of Binding entries, or an empty span if the ActionId is invalid.
 */
std::span<const Binding> DogInput::GetBindings(ActionId action) const noexcept
{
    const ActionData* data = GetAction(action);
    return data ? std::span<const Binding>(data->bindings) : std::span<const Binding>{};
}

/**
 * @brief Checks whether the specified action is currently down.
 * @param action ActionId to query.
 * @return True if the action is active; false otherwise.
 */
DOGbool  DogInput::IsActionDown(ActionId action) const noexcept { const ActionData* a = GetAction(action); return a && a->down; }

/**
 * @brief Checks whether the specified action was pressed during the current frame.
 * @param action ActionId to query.
 * @return True if the action transitioned to active this frame; false otherwise.
 */
DOGbool  DogInput::IsActionPressed(ActionId action) const noexcept { const ActionData* a = GetAction(action); return a && a->pressed; }

/**
 * @brief Checks whether the specified action was released during the current frame.
 * @param action ActionId to query.
 * @return True if the action transitioned to inactive this frame; false otherwise.
 */
DOGbool  DogInput::IsActionReleased(ActionId action) const noexcept { const ActionData* a = GetAction(action); return a && a->released; }

/**
 * @brief Returns the evaluated analog value of the specified action.
 * @param action ActionId to query.
 * @return Action value, or 0.0f if the ActionId is invalid.
 */
DOGfloat DogInput::GetActionValue(ActionId action) const noexcept { const ActionData* a = GetAction(action); return a ? a->value : 0.0f; }

/**
 * @brief Evaluates a single binding variant against the current keyboard, mouse, and gamepad state.
 * @param binding Binding variant to evaluate.
 * @return BindingEval containing analog value and pressed/released edge flags.
 */
DogInput::BindingEval DogInput::Evaluate(const Binding& binding) const
{
    return std::visit(Overloaded{
        [this](const KeyBinding& b) -> BindingEval
        {
            const DOGint k = ToIndex(b.key);
            return { m_keys.IsDown(k) ? 1.0f : 0.0f, m_keys.IsPressed(k), m_keys.IsReleased(k) };
        },
        [this](const MouseButtonBinding& b) -> BindingEval
        {
            const DOGint k = ToIndex(b.button);
            return { m_mouse.IsDown(k) ? 1.0f : 0.0f, m_mouse.IsPressed(k), m_mouse.IsReleased(k) };
        },
        [this](const GamepadButtonBinding& b) -> BindingEval
        {
            BindingEval e;
            const DOGint button = ToIndex(b.button);
            const std::pair<DOGint, DOGint> range = PadRange(b.pad);
            for (DOGint i = range.first; i < range.second; ++i)
            {
                const Gamepad& pad = m_gamepads[i];
                if (pad.buttons.IsDown(button)) e.value = 1.0f;
                e.pressed = e.pressed || pad.buttons.IsPressed(button);
                e.released = e.released || pad.buttons.IsReleased(button);
            }
            return e;
        },
        [this](const GamepadAxisBinding& b) -> BindingEval
        {
            BindingEval e;
            const std::pair<DOGint, DOGint> range = PadRange(b.pad);
            for (DOGint i = range.first; i < range.second; ++i)
            {
                const DOGfloat v = m_gamepads[i].axes[static_cast<DOGsize>(ToIndex(b.axis))] * b.scale;
                if (std::abs(v) > std::abs(e.value)) e.value = v;
            }
            return e;
        },
        [this](const KeyAxisBinding& b) -> BindingEval
        {
            BindingEval e;
            e.value = (m_keys.IsDown(ToIndex(b.positive)) ? 1.0f : 0.0f)
                    - (m_keys.IsDown(ToIndex(b.negative)) ? 1.0f : 0.0f);
            return e;
        },
        [this](const MouseAxisBinding& b) -> BindingEval
        {
            DOGfloat v = 0.0f;
            switch (b.axis)
            {
            case MouseAxis::DeltaX:  v = m_mouseDelta.x; break;
            case MouseAxis::DeltaY:  v = m_mouseDelta.y; break;
            case MouseAxis::ScrollX: v = m_scroll.x;     break;
            case MouseAxis::ScrollY: v = m_scroll.y;     break;
            }
            BindingEval e;
            e.value = v * b.scale;
            return e;
        }
        }, binding);
}

/**
 * @brief Evaluates every registered action's bindings and updates its down, pressed, released, and value state.
 */
DOGvoid DogInput::UpdateActions()
{
    for (ActionData& action : m_actions)
    {
        const DOGbool wasDown = action.down;

        DOGfloat best = 0.0f;
        DOGbool anyPressed = false;
        DOGbool anyReleased = false;

        for (const Binding& binding : action.bindings)
        {
            const BindingEval e = Evaluate(binding);
            if (std::abs(e.value) > std::abs(best)) best = e.value;
            anyPressed = anyPressed || e.pressed;
            anyReleased = anyReleased || e.released;
        }

        action.value = best;
        action.down = std::abs(best) >= m_actionThreshold;
        action.pressed = anyPressed || (action.down && !wasDown);
        action.released = (!action.down && wasDown) || (anyReleased && !action.down);
    }
}

/**
 * @brief Polls for the first keyboard key, mouse button, or gamepad button pressed during the current frame.
 * @return First detected Binding if any input was pressed this frame; std::nullopt otherwise.
 */
std::optional<Binding> DogInput::PollAnyBinding() const
{
    for (DOGint k = 1; k < static_cast<DOGint>(kKeyCount); ++k)   // 0 = Key::Unknown
        if (m_keys.IsPressed(k)) return Binding{ KeyBinding{ static_cast<Key>(k) } };

    for (DOGint b = 0; b < static_cast<DOGint>(kMouseButtonCount); ++b)
        if (m_mouse.IsPressed(b)) return Binding{ MouseButtonBinding{ static_cast<MouseButton>(b) } };

    for (const Gamepad& pad : m_gamepads)
    {
        if (!pad.connected) continue;
        for (DOGint b = 0; b < static_cast<DOGint>(kGamepadButtonCount); ++b)
            if (pad.buttons.IsPressed(b))
                return Binding{ GamepadButtonBinding{ static_cast<GamepadButton>(b), kAnyGamepad } };
    }
    return std::nullopt;
}
