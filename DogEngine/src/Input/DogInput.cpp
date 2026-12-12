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
        std::pair<int, int> PadRange(int pad) noexcept
        {
            if (pad == kAnyGamepad)             return { 0, kMaxGamepads };
            if (pad >= 0 && pad < kMaxGamepads) return { pad, pad + 1 };
            return { 0, 0 };
        }
    } // namespace
} // namespace Dog

struct DogInput::BindingEval
{
    float value = 0.0f;
    bool  pressed = false;
    bool  released = false;
};

// ------------------------------------------------------------------
// Ciclo de vida
// ------------------------------------------------------------------
DogInput::DogInput(std::unique_ptr<IDogInputBackend> backend)
    : m_backend(std::move(backend))
{
    if (!m_backend)
        throw std::invalid_argument("Dog::Input: el backend no puede ser nulo");

    double x = 0.0, y = 0.0;
    m_backend->QueryMousePosition(x, y);
    m_mousePos = { static_cast<float>(x), static_cast<float>(y) };
}

DogInput::~DogInput() = default;

void DogInput::NewFrame()
{
    m_keys.NewFrame();
    m_mouse.NewFrame();
    for (Gamepad& pad : m_gamepads) pad.buttons.NewFrame();

    m_mouseDelta = {};
    m_scroll = {};
    m_typedText.clear();
    m_events.clear();
}

void DogInput::Update()
{
    m_pending.clear();
    m_backend->PumpEvents(m_pending);
    for (const InputEvent& event : m_pending)
        Process(event);

    UpdateGamepads();
    UpdateActions();
}

void DogInput::Poll()
{
    NewFrame();
    Update();
}

void DogInput::Process(const InputEvent& event)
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
            m_mousePos = { static_cast<float>(e.x), static_cast<float>(e.y) };
            m_mouseDelta.x += static_cast<float>(e.dx);
            m_mouseDelta.y += static_cast<float>(e.dy);
        },
        [this](const ScrollEvent& e)
        {
            m_scroll.x += static_cast<float>(e.dx);
            m_scroll.y += static_cast<float>(e.dy);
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

void DogInput::SetCursorMode(CursorMode mode)
{
    m_backend->SetCursorMode(mode);
    m_cursorMode = mode;
}

bool DogInput::LoadGamepadMappings(const std::filesystem::path& file)
{
    return m_backend->LoadGamepadMappings(file);
}

int DogInput::LoadGamepadMappingsFromPaths(std::initializer_list<std::filesystem::path> files)
{
    int loaded = 0;
    for (const std::filesystem::path& file : files)
        if (m_backend->LoadGamepadMappings(file)) ++loaded;

    return loaded;
}

// ------------------------------------------------------------------
// Gamepads
// ------------------------------------------------------------------
void DogInput::UpdateGamepads()
{
    for (int i = 0; i < kMaxGamepads; ++i)
    {
        Gamepad& pad = m_gamepads[i];

        GamepadRawState raw;
        const bool present = m_backend->ReadGamepad(i, raw);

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

        for (int b = 0; b < static_cast<int>(kGamepadButtonCount); ++b)
        {
            if (raw.buttons[b]) pad.buttons.Press(b);
            else                pad.buttons.Release(b);
        }

        // Sticks: deadzone radial con reescalado
        const auto processStick = [&](GamepadAxis axisX, GamepadAxis axisY)
            {
                const int ix = ToIndex(axisX);
                const int iy = ToIndex(axisY);
                float x = raw.axes[ix];
                float y = raw.axes[iy];
                const float magnitude = std::sqrt(x * x + y * y);

                if (magnitude < m_stickDeadzone)
                {
                    x = 0.0f;
                    y = 0.0f;
                }
                else
                {
                    const float scaled = std::min((magnitude - m_stickDeadzone) / (1.0f - m_stickDeadzone), 1.0f);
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
                const int i2 = ToIndex(axis);
                const float v = std::clamp(raw.axes[i2], 0.0f, 1.0f);
                pad.axes[i2] = v < m_triggerDeadzone ? 0.0f : v;
            };
        processTrigger(GamepadAxis::LeftTrigger);
        processTrigger(GamepadAxis::RightTrigger);
    }
}

bool DogInput::IsGamepadConnected(int pad) const noexcept
{
    const auto [first, last] = PadRange(pad);
    for (int i = first; i < last; ++i)
        if (m_gamepads[i].connected) return true;
    return false;
}

std::string_view DogInput::GamepadName(int pad) const noexcept
{
    const auto [first, last] = PadRange(pad);
    for (int i = first; i < last; ++i)
        if (m_gamepads[i].connected) return m_gamepads[i].name;
    return {};
}

bool DogInput::IsGamepadButtonDown(GamepadButton b, int pad) const noexcept
{
    const auto [first, last] = PadRange(pad);
    for (int i = first; i < last; ++i)
        if (m_gamepads[i].buttons.IsDown(ToIndex(b))) return true;
    return false;
}

bool DogInput::IsGamepadButtonPressed(GamepadButton b, int pad) const noexcept
{
    const auto [first, last] = PadRange(pad);
    for (int i = first; i < last; ++i)
        if (m_gamepads[i].buttons.IsPressed(ToIndex(b))) return true;
    return false;
}

bool DogInput::IsGamepadButtonReleased(GamepadButton b, int pad) const noexcept
{
    const auto [first, last] = PadRange(pad);
    for (int i = first; i < last; ++i)
        if (m_gamepads[i].buttons.IsReleased(ToIndex(b))) return true;
    return false;
}

float DogInput::GetGamepadAxis(GamepadAxis axis, int pad) const noexcept
{
    float best = 0.0f;
    const auto [first, last] = PadRange(pad);
    for (int i = first; i < last; ++i)
    {
        const float v = m_gamepads[i].axes[static_cast<std::size_t>(ToIndex(axis))];
        if (std::abs(v) > std::abs(best)) best = v;
    }
    return best;
}

glm::vec2 DogInput::Stick(int pad, GamepadAxis ax, GamepadAxis ay) const noexcept
{
    // Con kAnyGamepad se toma el stick de mayor magnitud (x e y siempre del mismo mando)
    glm::vec2  best;
    float bestMagnitude = 0.0f;
    const auto [first, last] = PadRange(pad);
    for (int i = first; i < last; ++i)
    {
        const float x = m_gamepads[i].axes[static_cast<std::size_t>(ToIndex(ax))];
        const float y = m_gamepads[i].axes[static_cast<std::size_t>(ToIndex(ay))];
        const float m = x * x + y * y;
        if (m > bestMagnitude)
        {
            bestMagnitude = m;
            best = { x, y };
        }
    }
    return best;
}

glm::vec2 DogInput::LeftStick(int pad) const noexcept { return Stick(pad, GamepadAxis::LeftX, GamepadAxis::LeftY); }
glm::vec2 DogInput::RightStick(int pad) const noexcept { return Stick(pad, GamepadAxis::RightX, GamepadAxis::RightY); }

// ------------------------------------------------------------------
// Acciones
// ------------------------------------------------------------------
ActionId DogInput::CreateAction(std::string_view name)
{
    if (const auto it = m_actionLookup.find(name); it != m_actionLookup.end())
        return it->second;

    const auto id = static_cast<ActionId>(m_actions.size());
    m_actions.push_back(ActionData{ std::string(name) });
    m_actionLookup.emplace(std::string(name), id);
    return id;
}

std::optional<ActionId> DogInput::FindAction(std::string_view name) const
{
    if (const auto it = m_actionLookup.find(name); it != m_actionLookup.end())
        return it->second;
    return std::nullopt;
}

const DogInput::ActionData* DogInput::GetAction(ActionId id) const noexcept
{
    return id < m_actions.size() ? &m_actions[id] : nullptr;
}

void DogInput::Bind(ActionId action, Binding binding)
{
    if (action < m_actions.size())
        m_actions[action].bindings.push_back(std::move(binding));
}

void DogInput::ClearBindings(ActionId action)
{
    if (action < m_actions.size())
        m_actions[action].bindings.clear();
}

std::span<const Binding> DogInput::GetBindings(ActionId action) const noexcept
{
    const ActionData* data = GetAction(action);
    return data ? std::span<const Binding>(data->bindings) : std::span<const Binding>{};
}

bool  DogInput::IsActionDown(ActionId action) const noexcept { const auto* a = GetAction(action); return a && a->down; }
bool  DogInput::IsActionPressed(ActionId action) const noexcept { const auto* a = GetAction(action); return a && a->pressed; }
bool  DogInput::IsActionReleased(ActionId action) const noexcept { const auto* a = GetAction(action); return a && a->released; }
float DogInput::GetActionValue(ActionId action) const noexcept { const auto* a = GetAction(action); return a ? a->value : 0.0f; }

auto DogInput::Evaluate(const Binding& binding) const -> BindingEval
{
    return std::visit(Overloaded{
        [this](const KeyBinding& b) -> BindingEval
        {
            const int k = ToIndex(b.key);
            return { m_keys.IsDown(k) ? 1.0f : 0.0f, m_keys.IsPressed(k), m_keys.IsReleased(k) };
        },
        [this](const MouseButtonBinding& b) -> BindingEval
        {
            const int k = ToIndex(b.button);
            return { m_mouse.IsDown(k) ? 1.0f : 0.0f, m_mouse.IsPressed(k), m_mouse.IsReleased(k) };
        },
        [this](const GamepadButtonBinding& b) -> BindingEval
        {
            BindingEval e;
            const int button = ToIndex(b.button);
            const auto [first, last] = PadRange(b.pad);
            for (int i = first; i < last; ++i)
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
            const auto [first, last] = PadRange(b.pad);
            for (int i = first; i < last; ++i)
            {
                const float v = m_gamepads[i].axes[static_cast<std::size_t>(ToIndex(b.axis))] * b.scale;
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
            float v = 0.0f;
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

void DogInput::UpdateActions()
{
    for (ActionData& action : m_actions)
    {
        const bool wasDown = action.down;

        float best = 0.0f;
        bool anyPressed = false;
        bool anyReleased = false;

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

std::optional<Binding> DogInput::PollAnyBinding() const
{
    for (int k = 1; k < static_cast<int>(kKeyCount); ++k)   // 0 = Key::Unknown
        if (m_keys.IsPressed(k)) return Binding{ KeyBinding{ static_cast<Key>(k) } };

    for (int b = 0; b < static_cast<int>(kMouseButtonCount); ++b)
        if (m_mouse.IsPressed(b)) return Binding{ MouseButtonBinding{ static_cast<MouseButton>(b) } };

    for (const Gamepad& pad : m_gamepads)
    {
        if (!pad.connected) continue;
        for (int b = 0; b < static_cast<int>(kGamepadButtonCount); ++b)
            if (pad.buttons.IsPressed(b))
                return Binding{ GamepadButtonBinding{ static_cast<GamepadButton>(b), kAnyGamepad } };
    }
    return std::nullopt;
}
