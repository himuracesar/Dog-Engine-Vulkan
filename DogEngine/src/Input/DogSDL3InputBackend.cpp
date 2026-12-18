#include <Core/DogEnginePCH.h>

#include "Input/DogSDL3InputBackend.h"

#include <SDL3/SDL.h>

#include <algorithm>

namespace Dog
{
    /**
     * @brief Translates an SDL_Scancode into the engine's layout-independent Key enum.
     * @param sc SDL physical scancode to convert.
     * @return Corresponding Dog::Key value, or Key::Unknown if unmapped.
     */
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

    /**
     * @brief Translates an SDL mouse button index into a Dog::MouseButton value.
     * @param button SDL mouse button identifier.
     * @param out Output parameter receiving the converted MouseButton on success.
     * @return True if the button is mapped; false otherwise.
     */
    DOGbool ConvertMouseButton(DOGuint8 button, MouseButton& out) noexcept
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

    /**
     * @brief Converts SDL modifier flags into the engine's Dog::Mod bitmask.
     * @param mods SDL_Keymod bitmask from SDL events or state queries.
     * @return Integer bitmask combining Dog::Mod flags.
     */
    DOGint ConvertMods(SDL_Keymod mods) noexcept
    {
        DOGint result = 0;
        if (mods & SDL_KMOD_SHIFT) result |= Mod::Shift;
        if (mods & SDL_KMOD_CTRL)  result |= Mod::Control;
        if (mods & SDL_KMOD_ALT)   result |= Mod::Alt;
        if (mods & SDL_KMOD_GUI)   result |= Mod::Super;
        return result;
    }

    // SDL entrega el texto en UTF-8; aqui se convierte a codepoints
    /**
     * @brief Decodes a null-terminated UTF-8 string into UTF-32 codepoints and appends CharEvents.
     * @param text Null-terminated UTF-8 string provided by SDL text input events.
     * @param out Output vector receiving decoded CharEvent items.
     */
    DOGvoid DecodeUtf8(const DOGchar* text, std::vector<InputEvent>& out)
    {
        const DOGuint8* p = reinterpret_cast<const DOGuint8*>(text);
        while (*p)
        {
            char32_t cp = 0;
            DOGint   extra = 0;
            if (*p < 0x80) { cp = *p;        extra = 0; }
            else if ((*p & 0xE0) == 0xC0) { cp = *p & 0x1F; extra = 1; }
            else if ((*p & 0xF0) == 0xE0) { cp = *p & 0x0F; extra = 2; }
            else if ((*p & 0xF8) == 0xF0) { cp = *p & 0x07; extra = 3; }
            else { ++p; continue; }   // byte invalido
            ++p;

            for (DOGint i = 0; i < extra && (*p & 0xC0) == 0x80; ++i, ++p)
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

    /**
     * @brief Normalizes a signed 16-bit SDL axis value to the floating-point range [-1.0f, 1.0f].
     * @param value Raw signed 16-bit axis sample from SDL.
     * @return Normalized float in [-1.0f, 1.0f].
     */
    DOGfloat NormalizeAxis(DOGshort value) noexcept
    {
        return std::max(static_cast<DOGfloat>(value) / 32767.0f, -1.0f);
    }

    // Intensidad 0..1 -> rango de 16 bits que usa SDL para la vibracion
    /**
     * @brief Converts a normalized rumble intensity in [0, 1] to an unsigned 16-bit SDL rumble value.
     * @param intensity Normalized rumble intensity in [0, 1].
     * @return 16-bit unsigned integer scaled to [0, 65535].
     */
    DOGushort ToRumbleValue(DOGfloat intensity) noexcept
    {
        return static_cast<DOGushort>(std::clamp(intensity, 0.0f, 1.0f) * 65535.0f + 0.5f);
    }
}

// ------------------------------------------------------------------
using namespace Dog;

/**
 * @brief Constructs the SDL3 input backend, enables text input for the window, and opens connected gamepads.
 * @param window Non-null SDL_Window pointer associated with this backend.
 */
DogSDL3InputBackend::DogSDL3InputBackend(SDL_Window* window)
    : m_window(window)
    , m_windowId(SDL_GetWindowID(window))
{
    SDL_StartTextInput(window);

    RescanGamepads();   // mandos ya conectados antes de crear el backend
}

/**
 * @brief Scans all SDL-recognized gamepads and opens any that are not yet assigned to a slot.
 */
DOGvoid DogSDL3InputBackend::RescanGamepads()
{
    // SDL_GetGamepads solo lista los joysticks que SDL reconoce como gamepad
    // (con la base integrada o con mapeos cargados). OpenGamepad ignora los ya abiertos.
    DOGint count = 0;
    if (SDL_JoystickID* ids = SDL_GetGamepads(&count))
    {
        for (DOGint i = 0; i < count; ++i) OpenGamepad(ids[i]);
        SDL_free(ids);
    }
}

/**
 * @brief Destructor. Closes all open SDL gamepad handles and stops text input on the window.
 */
DogSDL3InputBackend::~DogSDL3InputBackend()
{
    for (SDL_Gamepad*& pad : m_pads)
    {
        if (pad) SDL_CloseGamepad(pad);
        pad = nullptr;
    }
    SDL_StopTextInput(m_window);
}

/**
 * @brief Registers a passthrough callback invoked for each polled SDL_Event prior to translation.
 * @param callback Function invoked with every polled SDL_Event.
 */
DOGvoid DogSDL3InputBackend::SetEventPassthrough(std::function<DOGvoid(const SDL_Event&)> callback)
{
    m_passthrough = std::move(callback);
}

/**
 * @brief Opens the SDL gamepad matching joystickId and stores it in the first available slot.
 * @param joystickId SDL joystick instance identifier.
 */
DOGvoid DogSDL3InputBackend::OpenGamepad(DOGuint joystickId)
{
    DOGint freeSlot = -1;
    for (DOGint i = 0; i < kMaxGamepads; ++i)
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

/**
 * @brief Closes any open SDL gamepad matching joystickId and frees its slot.
 * @param joystickId SDL joystick instance identifier.
 */
DOGvoid DogSDL3InputBackend::CloseGamepad(DOGuint joystickId)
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

/**
 * @brief Polls SDL events, invokes the passthrough callback, and appends normalized InputEvent items to out.
 * @param out Output vector receiving normalized input events.
 */
DOGvoid DogSDL3InputBackend::PumpEvents(std::vector<InputEvent>& out)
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

/**
 * @brief Reads and normalizes button and axis state from the SDL gamepad in the given slot.
 * @param slot Gamepad slot index in [0, kMaxGamepads - 1].
 * @param out Output structure receiving normalized button and axis values.
 * @return True if an open gamepad occupies the slot; false otherwise.
 */
DOGbool DogSDL3InputBackend::ReadGamepad(DOGint slot, GamepadRawState& out)
{
    if (slot < 0 || slot >= kMaxGamepads || !m_pads[slot]) return false;
    SDL_Gamepad* pad = m_pads[slot];

    for (DOGsize b = 0; b < kGamepadButtonCount; ++b)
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

/**
 * @brief Returns the human-readable name of the SDL gamepad in the given slot.
 * @param slot Gamepad slot index in [0, kMaxGamepads - 1].
 * @return Gamepad name string, or an empty string if the slot is empty or unnamed.
 */
std::string DogSDL3InputBackend::GamepadName(DOGint slot) const
{
    if (slot < 0 || slot >= kMaxGamepads || !m_pads[slot]) return {};
    const DOGchar* name = SDL_GetGamepadName(m_pads[slot]);
    return name ? name : std::string{};
}

/**
 * @brief Applies the requested cursor visibility and relative mouse mode to the SDL window.
 * @param mode Target cursor mode (Normal, Hidden, or Locked).
 */
DOGvoid DogSDL3InputBackend::SetCursorMode(CursorMode mode)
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

/**
 * @brief Queries the current mouse cursor coordinates from SDL.
 * @param x Output parameter receiving the X coordinate in pixels.
 * @param y Output parameter receiving the Y coordinate in pixels.
 */
DOGvoid DogSDL3InputBackend::QueryMousePosition(DOGdouble& x, DOGdouble& y) const
{
    DOGfloat fx = 0.0f, fy = 0.0f;
    SDL_GetMouseState(&fx, &fy);
    x = fx;
    y = fy;
}

/**
 * @brief Loads gamepad mappings from a UTF-8 file path using SDL_AddGamepadMappingsFromFile and rescans pads.
 * @param file Path to the gamecontrollerdb.txt formatted file.
 * @return True if the file existed and SDL loaded the mappings; false otherwise.
 */
DOGbool DogSDL3InputBackend::LoadGamepadMappings(const std::filesystem::path& file)
{
    std::error_code ec;
    if (!std::filesystem::exists(file, ec)) return false;   // no existe: no es un error

    // SDL espera la ruta en UTF-8 (file.string() en Windows seria la pagina de codigos local)
    const std::u8string u8 = file.u8string();
    const std::string path(reinterpret_cast<const DOGchar*>(u8.c_str()), u8.size());

    if (SDL_AddGamepadMappingsFromFile(path.c_str()) < 0)
        return false;

    // Algunos mandos ya conectados pueden pasar a ser reconocidos con los nuevos mapeos
    RescanGamepads();
    return true;
}

// ------------------------------------------------------------------
// Vibracion
// ------------------------------------------------------------------
/**
 * @brief Checks whether the SDL gamepad in the specified slot reports rumble capability.
 * @param slot Gamepad slot index in [0, kMaxGamepads - 1].
 * @return True if rumble is supported by the gamepad; false otherwise.
 */
DOGbool DogSDL3InputBackend::SupportsRumble(DOGint slot) const
{
    if (slot < 0 || slot >= kMaxGamepads || !m_pads[slot]) return false;

    // Si tu version de SDL3 no define esta propiedad, usa SDL_GetGamepadProperties /
    // SDL_PROP_JOYSTICK_CAP_RUMBLE_BOOLEAN sobre el joystick del mando.
    const SDL_PropertiesID props = SDL_GetGamepadProperties(m_pads[slot]);
    return props != 0 && SDL_GetBooleanProperty(props, SDL_PROP_GAMEPAD_CAP_RUMBLE_BOOLEAN, false);
}

/**
 * @brief Sends a motor rumble command to the SDL gamepad in the specified slot.
 * @param slot Gamepad slot index in [0, kMaxGamepads - 1].
 * @param low Low-frequency motor intensity in [0, 1].
 * @param high High-frequency motor intensity in [0, 1].
 * @param durationMs Vibration duration in milliseconds.
 * @return True if SDL accepted the rumble command; false otherwise.
 */
DOGbool DogSDL3InputBackend::Rumble(DOGint slot, DOGfloat low, DOGfloat high, DOGuint durationMs)
{
    if (slot < 0 || slot >= kMaxGamepads || !m_pads[slot]) return false;
    return SDL_RumbleGamepad(m_pads[slot], ToRumbleValue(low), ToRumbleValue(high), durationMs);
}

/**
 * @brief Sends a trigger-motor rumble command to the SDL gamepad in the specified slot.
 * @param slot Gamepad slot index in [0, kMaxGamepads - 1].
 * @param left Left trigger intensity in [0, 1].
 * @param right Right trigger intensity in [0, 1].
 * @param durationMs Vibration duration in milliseconds.
 * @return True if SDL accepted the trigger rumble command; false otherwise.
 */
DOGbool DogSDL3InputBackend::RumbleTriggers(DOGint slot, DOGfloat left, DOGfloat right, DOGuint durationMs)
{
    if (slot < 0 || slot >= kMaxGamepads || !m_pads[slot]) return false;
    return SDL_RumbleGamepadTriggers(m_pads[slot], ToRumbleValue(left), ToRumbleValue(right), durationMs);
}

/**
 * @brief Creates a new DogSDL3InputBackend wrapped in an IDogInputBackend unique pointer.
 * @param window SDL_Window pointer associated with the backend.
 * @return Unique pointer to the created IDogInputBackend instance.
 */
std::unique_ptr<IDogInputBackend> CreateDogSDL3InputBackend(SDL_Window* window)
{
    return std::make_unique<DogSDL3InputBackend>(window);
}
