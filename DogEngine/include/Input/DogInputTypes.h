#pragma once

// DogInputTypes.h - Tipos compartidos por Input y por los backends.
// No depende de GLFW ni de SDL: el codigo del juego solo ve estos tipos.

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string_view>
#include <variant>

namespace Dog
{
    using ActionId = std::uint32_t;

    inline constexpr ActionId kInvalidAction = ~ActionId{ 0 };
    inline constexpr int      kMaxGamepads = 4;
    inline constexpr int      kAnyGamepad = -1;

    // Modificadores (bitmask), independientes del backend
    namespace Mod
    {
        inline constexpr int Shift = 1;
        inline constexpr int Control = 2;
        inline constexpr int Alt = 4;
        inline constexpr int Super = 8;
    }

    // Teclas por POSICION fisica (como los keycodes de GLFW y los scancodes de SDL):
    // W esta en la misma posicion en QWERTY, AZERTY o Dvorak.
    // A..Z, Num0..Num9, F1..F12 y Keypad0..Keypad9 son contiguos a proposito.
    enum class Key : std::uint16_t
    {
        Unknown = 0,
        A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
        Num0, Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9,
        F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,
        Keypad0, Keypad1, Keypad2, Keypad3, Keypad4, Keypad5, Keypad6, Keypad7, Keypad8, Keypad9,
        KeypadDecimal, KeypadDivide, KeypadMultiply, KeypadSubtract, KeypadAdd, KeypadEnter,
        Space, Enter, Escape, Tab, Backspace, Insert, Delete, Home, End, PageUp, PageDown,
        Left, Right, Up, Down,
        Grave, Minus, Equal, LeftBracket, RightBracket, Backslash, Semicolon, Apostrophe, Comma, Period, Slash,
        CapsLock, ScrollLock, NumLock, PrintScreen, Pause,
        LeftShift, RightShift, LeftControl, RightControl, LeftAlt, RightAlt, LeftSuper, RightSuper, Menu,
        Count
    };

    enum class MouseButton : std::uint8_t { Left, Right, Middle, X1, X2, Count };

    enum class GamepadButton : std::uint8_t
    {
        A, B, X, Y,
        LeftBumper, RightBumper,
        Back, Start, Guide,
        LeftThumb, RightThumb,
        DpadUp, DpadRight, DpadDown, DpadLeft,
        Count
    };

    // Convenciones del motor: sticks -1..1 con arriba = +1, gatillos 0..1
    enum class GamepadAxis : std::uint8_t
    {
        LeftX, LeftY, RightX, RightY,
        LeftTrigger, RightTrigger,
        Count
    };

    enum class MouseAxis : std::uint8_t { DeltaX, DeltaY, ScrollX, ScrollY };
    enum class CursorMode : std::uint8_t { Normal, Hidden, Locked };
    enum class KeyAction : std::uint8_t { Release = 0, Press = 1, Repeat = 2 };

    inline constexpr std::size_t kKeyCount = static_cast<std::size_t>(Key::Count);
    inline constexpr std::size_t kMouseButtonCount = static_cast<std::size_t>(MouseButton::Count);
    inline constexpr std::size_t kGamepadButtonCount = static_cast<std::size_t>(GamepadButton::Count);
    inline constexpr std::size_t kGamepadAxisCount = static_cast<std::size_t>(GamepadAxis::Count);

    constexpr int ToIndex(Key k) noexcept { return static_cast<int>(k); }
    constexpr int ToIndex(MouseButton b) noexcept { return static_cast<int>(b); }
    constexpr int ToIndex(GamepadButton b) noexcept { return static_cast<int>(b); }
    constexpr int ToIndex(GamepadAxis a) noexcept { return static_cast<int>(a); }

    // Util para los backends: first + offset dentro de un rango contiguo (A..Z, F1..F12, ...)
    constexpr Key OffsetKey(Key first, int offset) noexcept
    {
        return static_cast<Key>(static_cast<int>(first) + offset);
    }

    // ------------------------------------------------------------------
    // Bindings
    // ------------------------------------------------------------------
    struct KeyBinding { Key key = Key::Unknown; };
    struct MouseButtonBinding { MouseButton button = MouseButton::Left; };
    struct GamepadButtonBinding { GamepadButton button = GamepadButton::A; int pad = kAnyGamepad; };
    struct GamepadAxisBinding { GamepadAxis axis = GamepadAxis::LeftX; float scale = 1.0f; int pad = kAnyGamepad; };
    struct KeyAxisBinding { Key negative = Key::Unknown; Key positive = Key::Unknown; };  // p.ej. A / D
    struct MouseAxisBinding { MouseAxis axis = MouseAxis::DeltaX; float scale = 1.0f; };

    using Binding = std::variant<
        KeyBinding,
        MouseButtonBinding,
        GamepadButtonBinding,
        GamepadAxisBinding,
        KeyAxisBinding,
        MouseAxisBinding>;

    // ------------------------------------------------------------------
    // Eventos normalizados (los producen los backends, los consume Input)
    // ------------------------------------------------------------------
    struct KeyEvent { Key key; KeyAction action; int mods; };
    struct MouseButtonEvent { MouseButton button; KeyAction action; int mods; };
    struct MouseMoveEvent { double x; double y; double dx; double dy; };   // posicion en pixeles + movimiento desde el evento anterior
    struct ScrollEvent { double dx; double dy; };
    struct CharEvent { char32_t codepoint; };
    struct GamepadEvent { int pad; bool connected; };                    // lo genera Input
    struct FocusEvent { bool focused; };

    using InputEvent = std::variant<
        KeyEvent, MouseButtonEvent, MouseMoveEvent,
        ScrollEvent, CharEvent, GamepadEvent, FocusEvent>;

    // Estado "crudo" de un mando, ya normalizado por el backend (sin deadzone)
    struct GamepadRawState
    {
        std::array<bool, kGamepadButtonCount> buttons{};
        std::array<float, kGamepadAxisCount>   axes{};
    };

    namespace detail
    {
        // Botones con flags "pressed/released" por frame: no pierde un toque
        // rapido (press + release dentro del mismo frame).
        template <std::size_t N>
        struct ButtonSet
        {
            std::array<bool, N> down{};
            std::array<bool, N> pressed{};
            std::array<bool, N> released{};

            static constexpr bool Valid(int i) noexcept { return i >= 0 && static_cast<std::size_t>(i) < N; }

            void NewFrame() noexcept { pressed.fill(false); released.fill(false); }

            void Press(int i) noexcept
            {
                if (!Valid(i) || down[i]) return;
                down[i] = true;
                pressed[i] = true;
            }

            void Release(int i) noexcept
            {
                if (!Valid(i) || !down[i]) return;
                down[i] = false;
                released[i] = true;
            }

            void ReleaseAll() noexcept
            {
                for (int i = 0; i < static_cast<int>(N); ++i) Release(i);
            }

            bool IsDown(int i) const noexcept { return Valid(i) && down[i]; }
            bool IsPressed(int i) const noexcept { return Valid(i) && pressed[i]; }
            bool IsReleased(int i) const noexcept { return Valid(i) && released[i]; }
        };

        // Hash transparente: permite buscar en unordered_map<std::string, ...> con string_view
        struct StringHash
        {
            using is_transparent = void;
            std::size_t operator()(std::string_view s) const noexcept { return std::hash<std::string_view>{}(s); }
        };
    } // namespace detail
} // namespace Dog
