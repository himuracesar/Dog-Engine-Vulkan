#include <Core/DogEnginePCH.h>

#include "Input/DogSDL3InputBackend.h"

#include <SDL3/SDL.h>

#include <algorithm>

namespace Dog
{
    Key ConvertScancode(SDL_Scancode sc) noexcept
    {
        if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z)    return OffsetKey(Key::A, sc - SDL_SCANCODE_A);
        if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_9)    return OffsetKey(Key::Num1, sc - SDL_SCANCODE_1);
        if (sc == SDL_SCANCODE_0)                               return Key::Num0;
        if (sc >= SDL_SCANCODE_F1 && sc <= SDL_SCANCODE_F12)  return OffsetKey(Key::F1, sc - SDL_SCANCODE_F1);
        if (sc >= SDL_SCANCODE_KP_1 && sc <= SDL_SCANCODE_KP_9) return OffsetKey(Key::Keypad1, sc - SDL_SCANCODE_KP_1);
        if (sc == SDL_SCANCODE_KP_0)                            return Key::Keypad0;

        switch (sc)
        {
        case SDL_SCANCODE_KP_PERIOD:   return Key::KeypadDecimal;
        case SDL_SCANCODE_KP_DIVIDE:   return Key::KeypadDivide;
        case SDL_SCANCODE_KP_MULTIPLY: return Key::KeypadMultiply;
        case SDL_SCANCODE_KP_MINUS:    return Key::KeypadSubtract;
        case SDL_SCANCODE_KP_PLUS:     return Key::KeypadAdd;
        case SDL_SCANCODE_KP_ENTER:    return Key::KeypadEnter;

        case SDL_SCANCODE_SPACE:       return Key::Space;
        case SDL_SCANCODE_RETURN:      return Key::Enter;
        case SDL_SCANCODE_ESCAPE:      return Key::Escape;
        case SDL_SCANCODE_TAB:         return Key::Tab;
        case SDL_SCANCODE_BACKSPACE:   return Key::Backspace;
        case SDL_SCANCODE_INSERT:      return Key::Insert;
        case SDL_SCANCODE_DELETE:      return Key::Delete;
        case SDL_SCANCODE_HOME:        return Key::Home;
        case SDL_SCANCODE_END:         return Key::End;
        case SDL_SCANCODE_PAGEUP:      return Key::PageUp;
        case SDL_SCANCODE_PAGEDOWN:    return Key::PageDown;

        case SDL_SCANCODE_LEFT:        return Key::Left;
        case SDL_SCANCODE_RIGHT:       return Key::Right;
        case SDL_SCANCODE_UP:          return Key::Up;
        case SDL_SCANCODE_DOWN:        return Key::Down;

        case SDL_SCANCODE_GRAVE:        return Key::Grave;
        case SDL_SCANCODE_MINUS:        return Key::Minus;
        case SDL_SCANCODE_EQUALS:       return Key::Equal;
        case SDL_SCANCODE_LEFTBRACKET:  return Key::LeftBracket;
        case SDL_SCANCODE_RIGHTBRACKET: return Key::RightBracket;
        case SDL_SCANCODE_BACKSLASH:    return Key::Backslash;
        case SDL_SCANCODE_SEMICOLON:    return Key::Semicolon;
        case SDL_SCANCODE_APOSTROPHE:   return Key::Apostrophe;
        case SDL_SCANCODE_COMMA:        return Key::Comma;
        case SDL_SCANCODE_PERIOD:       return Key::Period;
        case SDL_SCANCODE_SLASH:        return Key::Slash;

        case SDL_SCANCODE_CAPSLOCK:     return Key::CapsLock;
        case SDL_SCANCODE_SCROLLLOCK:   return Key::ScrollLock;
        case SDL_SCANCODE_NUMLOCKCLEAR: return Key::NumLock;
        case SDL_SCANCODE_PRINTSCREEN:  return Key::PrintScreen;
        case SDL_SCANCODE_PAUSE:        return Key::Pause;

        case SDL_SCANCODE_LSHIFT:       return Key::LeftShift;
        case SDL_SCANCODE_RSHIFT:       return Key::RightShift;
        case SDL_SCANCODE_LCTRL:        return Key::LeftControl;
        case SDL_SCANCODE_RCTRL:        return Key::RightControl;
        case SDL_SCANCODE_LALT:         return Key::LeftAlt;
        case SDL_SCANCODE_RALT:         return Key::RightAlt;
        case SDL_SCANCODE_LGUI:         return Key::LeftSuper;
        case SDL_SCANCODE_RGUI:         return Key::RightSuper;
        case SDL_SCANCODE_APPLICATION:  return Key::Menu;
        default:                        return Key::Unknown;
        }
    }

    bool ConvertMouseButton(std::uint8_t button, MouseButton& out) noexcept
    {
        switch (button)
        {
        case SDL_BUTTON_LEFT:   out = MouseButton::Left;   return true;
        case SDL_BUTTON_RIGHT:  out = MouseButton::Right;  return true;
        case SDL_BUTTON_MIDDLE: out = MouseButton::Middle; return true;
        case SDL_BUTTON_X1:     out = MouseButton::X1;     return true;
        case SDL_BUTTON_X2:     out = MouseButton::X2;     return true;
        default:                return false;
        }
    }

    int ConvertMods(SDL_Keymod mods) noexcept
    {
        int result = 0;
        if (mods & SDL_KMOD_SHIFT) result |= Mod::Shift;
        if (mods & SDL_KMOD_CTRL)  result |= Mod::Control;
        if (mods & SDL_KMOD_ALT)   result |= Mod::Alt;
        if (mods & SDL_KMOD_GUI)   result |= Mod::Super;
        return result;
    }

    // SDL entrega el texto en UTF-8; aqui se convierte a codepoints
    void DecodeUtf8(const char* text, std::vector<InputEvent>& out)
    {
        const auto* p = reinterpret_cast<const unsigned char*>(text);
        while (*p)
        {
            char32_t cp = 0;
            int      extra = 0;
            if (*p < 0x80) { cp = *p;        extra = 0; }
            else if ((*p & 0xE0) == 0xC0) { cp = *p & 0x1F; extra = 1; }
            else if ((*p & 0xF0) == 0xE0) { cp = *p & 0x0F; extra = 2; }
            else if ((*p & 0xF8) == 0xF0) { cp = *p & 0x07; extra = 3; }
            else { ++p; continue; }   // byte invalido
            ++p;

            for (int i = 0; i < extra && (*p & 0xC0) == 0x80; ++i, ++p)
                cp = (cp << 6) | (*p & 0x3F);

            out.emplace_back(CharEvent{ cp });
        }
    }

    // Mismo orden que enum GamepadButton: A, B, X, Y, LB, RB, Back, Start, Guide, LS, RS, Up, Right, Down, Left
    constexpr SDL_GamepadButton kButtonMap[kGamepadButtonCount] =
    {
        SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH,
        SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,
        SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_START, SDL_GAMEPAD_BUTTON_GUIDE,
        SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK,
        SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_RIGHT,
        SDL_GAMEPAD_BUTTON_DPAD_DOWN, SDL_GAMEPAD_BUTTON_DPAD_LEFT
    };

    float NormalizeAxis(Sint16 value) noexcept
    {
        return std::max(static_cast<float>(value) / 32767.0f, -1.0f);
    }
}

// ------------------------------------------------------------------
using namespace Dog;

DogSDL3InputBackend::DogSDL3InputBackend(SDL_Window* window)
    : m_window(window)
    , m_windowId(SDL_GetWindowID(window))
{
    SDL_StartTextInput(window);

    RescanGamepads();   // mandos ya conectados antes de crear el backend
}

void DogSDL3InputBackend::RescanGamepads()
{
    // SDL_GetGamepads solo lista los joysticks que SDL reconoce como gamepad
    // (con la base integrada o con mapeos cargados). OpenGamepad ignora los ya abiertos.
    int count = 0;
    if (SDL_JoystickID* ids = SDL_GetGamepads(&count))
    {
        for (int i = 0; i < count; ++i) OpenGamepad(ids[i]);
        SDL_free(ids);
    }
}

DogSDL3InputBackend::~DogSDL3InputBackend()
{
    for (SDL_Gamepad*& pad : m_pads)
    {
        if (pad) SDL_CloseGamepad(pad);
        pad = nullptr;
    }
    SDL_StopTextInput(m_window);
}

void DogSDL3InputBackend::SetEventPassthrough(std::function<void(const SDL_Event&)> callback)
{
    m_passthrough = std::move(callback);
}

void DogSDL3InputBackend::OpenGamepad(std::uint32_t joystickId)
{
    int freeSlot = -1;
    for (int i = 0; i < kMaxGamepads; ++i)
    {
        if (m_pads[i])
        {
            if (SDL_GetGamepadID(m_pads[i]) == joystickId) return;   // ya abierto
        }
        else if (freeSlot < 0)
        {
            freeSlot = i;
        }
    }
    if (freeSlot < 0) return;   // no quedan slots

    if (SDL_Gamepad* pad = SDL_OpenGamepad(joystickId))
        m_pads[freeSlot] = pad;
}

void DogSDL3InputBackend::CloseGamepad(std::uint32_t joystickId)
{
    for (SDL_Gamepad*& pad : m_pads)
    {
        if (pad && SDL_GetGamepadID(pad) == joystickId)
        {
            SDL_CloseGamepad(pad);
            pad = nullptr;
        }
    }
}

void DogSDL3InputBackend::PumpEvents(std::vector<InputEvent>& out)
{
    SDL_Event e;
    while (SDL_PollEvent(&e))
    {
        if (m_passthrough) m_passthrough(e);

        switch (e.type)
        {
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
        {
            if (e.key.windowID != m_windowId) break;
            KeyAction action = KeyAction::Release;
            if (e.key.down) action = e.key.repeat ? KeyAction::Repeat : KeyAction::Press;
            out.emplace_back(KeyEvent{ ConvertScancode(e.key.scancode), action, ConvertMods(e.key.mod) });
            break;
        }
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
        {
            MouseButton button{};
            if (e.button.windowID != m_windowId || !ConvertMouseButton(e.button.button, button)) break;
            out.emplace_back(MouseButtonEvent{
                button, e.button.down ? KeyAction::Press : KeyAction::Release, ConvertMods(SDL_GetModState()) });
            break;
        }
        case SDL_EVENT_MOUSE_MOTION:
            if (e.motion.windowID != m_windowId) break;
            out.emplace_back(MouseMoveEvent{ e.motion.x, e.motion.y, e.motion.xrel, e.motion.yrel });
            break;

        case SDL_EVENT_MOUSE_WHEEL:
            if (e.wheel.windowID != m_windowId) break;
            out.emplace_back(ScrollEvent{ e.wheel.x, e.wheel.y });
            break;

        case SDL_EVENT_TEXT_INPUT:
            if (e.text.windowID != m_windowId) break;
            DecodeUtf8(e.text.text, out);
            break;

        case SDL_EVENT_WINDOW_FOCUS_GAINED:
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            if (e.window.windowID != m_windowId) break;
            out.emplace_back(FocusEvent{ e.type == SDL_EVENT_WINDOW_FOCUS_GAINED });
            break;

        case SDL_EVENT_GAMEPAD_ADDED:
            OpenGamepad(e.gdevice.which);
            break;

        case SDL_EVENT_GAMEPAD_REMOVED:
            CloseGamepad(e.gdevice.which);
            break;

        default:
            break;
        }
    }
}

bool DogSDL3InputBackend::ReadGamepad(int slot, GamepadRawState& out)
{
    if (slot < 0 || slot >= kMaxGamepads || !m_pads[slot]) return false;
    SDL_Gamepad* pad = m_pads[slot];

    for (std::size_t b = 0; b < kGamepadButtonCount; ++b)
        out.buttons[b] = SDL_GetGamepadButton(pad, kButtonMap[b]);

    // SDL: Y positiva hacia abajo (se invierte para que arriba = +1); gatillos 0..32767
    out.axes[ToIndex(GamepadAxis::LeftX)] = NormalizeAxis(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX));
    out.axes[ToIndex(GamepadAxis::LeftY)] = -NormalizeAxis(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY));
    out.axes[ToIndex(GamepadAxis::RightX)] = NormalizeAxis(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTX));
    out.axes[ToIndex(GamepadAxis::RightY)] = -NormalizeAxis(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTY));
    out.axes[ToIndex(GamepadAxis::LeftTrigger)] =
        std::clamp(NormalizeAxis(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER)), 0.0f, 1.0f);
    out.axes[ToIndex(GamepadAxis::RightTrigger)] =
        std::clamp(NormalizeAxis(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)), 0.0f, 1.0f);
    return true;
}

std::string DogSDL3InputBackend::GamepadName(int slot) const
{
    if (slot < 0 || slot >= kMaxGamepads || !m_pads[slot]) return {};
    const char* name = SDL_GetGamepadName(m_pads[slot]);
    return name ? name : std::string{};
}

void DogSDL3InputBackend::SetCursorMode(CursorMode mode)
{
    switch (mode)
    {
    case CursorMode::Normal:
        SDL_SetWindowRelativeMouseMode(m_window, false);
        SDL_ShowCursor();
        break;
    case CursorMode::Hidden:
        SDL_SetWindowRelativeMouseMode(m_window, false);
        SDL_HideCursor();
        break;
    case CursorMode::Locked:   // el modo relativo oculta y captura el cursor
        SDL_SetWindowRelativeMouseMode(m_window, true);
        break;
    }
}

void DogSDL3InputBackend::QueryMousePosition(double& x, double& y) const
{
    float fx = 0.0f, fy = 0.0f;
    SDL_GetMouseState(&fx, &fy);
    x = fx;
    y = fy;
}

bool DogSDL3InputBackend::LoadGamepadMappings(const std::filesystem::path& file)
{
    std::error_code ec;
    if (!std::filesystem::exists(file, ec)) return false;   // no existe: no es un error

    // SDL espera la ruta en UTF-8 (file.string() en Windows seria la pagina de codigos local)
    const auto u8 = file.u8string();
    const std::string path(reinterpret_cast<const char*>(u8.c_str()), u8.size());

    if (SDL_AddGamepadMappingsFromFile(path.c_str()) < 0)
        return false;

    // Algunos mandos ya conectados pueden pasar a ser reconocidos con los nuevos mapeos
    RescanGamepads();
    return true;
}

std::unique_ptr<IDogInputBackend> CreateDogSDL3InputBackend(SDL_Window* window)
{
    return std::make_unique<DogSDL3InputBackend>(window);
}
