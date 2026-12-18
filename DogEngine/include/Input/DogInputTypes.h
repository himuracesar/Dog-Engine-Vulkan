#pragma once

// DogInputTypes.h - Tipos compartidos por Input y por los backends.
// No depende de GLFW ni de SDL: el codigo del juego solo ve estos tipos.

#include <Core/DogEnginePCH.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string_view>
#include <variant>

namespace Dog
{
    using ActionId = DOGuint;

    inline constexpr ActionId kInvalidAction = ~ActionId{ 0 };
    inline constexpr DOGint   kMaxGamepads = 4;
    inline constexpr DOGint   kAnyGamepad = -1;

    // Modificadores (bitmask), independientes del backend
    namespace Mod
    {
        inline constexpr DOGint Shift = 1;
        inline constexpr DOGint Control = 2;
        inline constexpr DOGint Alt = 4;
        inline constexpr DOGint Super = 8;
    }

    // Teclas por POSICION fisica (como los keycodes de GLFW y los scancodes de SDL):
    // W esta en la misma posicion en QWERTY, AZERTY o Dvorak.
    // A..Z, Num0..Num9, F1..F12 y Keypad0..Keypad9 son contiguos a proposito.
    enum class Key : DOGushort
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

    enum class MouseButton : DOGuint8 { Left, Right, Middle, X1, X2, Count };

    enum class GamepadButton : DOGuint8
    {
        A, B, X, Y,
        LeftBumper, RightBumper,
        Back, Start, Guide,
        LeftThumb, RightThumb,
        DpadUp, DpadRight, DpadDown, DpadLeft,
        Count
    };

    // Convenciones del motor: sticks -1..1 con arriba = +1, gatillos 0..1
    enum class GamepadAxis : DOGuint8
    {
        LeftX, LeftY, RightX, RightY,
        LeftTrigger, RightTrigger,
        Count
    };

    enum class MouseAxis : DOGuint8 { DeltaX, DeltaY, ScrollX, ScrollY };
    enum class CursorMode : DOGuint8 { Normal, Hidden, Locked };
    enum class KeyAction : DOGuint8 { Release = 0, Press = 1, Repeat = 2 };

    inline constexpr DOGsize kKeyCount = static_cast<DOGsize>(Key::Count);
    inline constexpr DOGsize kMouseButtonCount = static_cast<DOGsize>(MouseButton::Count);
    inline constexpr DOGsize kGamepadButtonCount = static_cast<DOGsize>(GamepadButton::Count);
    inline constexpr DOGsize kGamepadAxisCount = static_cast<DOGsize>(GamepadAxis::Count);

    /**
     * @brief Converts a Key enum value to its integer array index.
     * @param k Key value to convert.
     * @return Zero-based integer index corresponding to the key.
     */
    constexpr DOGint ToIndex(Key k) noexcept { return static_cast<DOGint>(k); }

    /**
     * @brief Converts a MouseButton enum value to its integer array index.
     * @param b Mouse button value to convert.
     * @return Zero-based integer index corresponding to the mouse button.
     */
    constexpr DOGint ToIndex(MouseButton b) noexcept { return static_cast<DOGint>(b); }

    /**
     * @brief Converts a GamepadButton enum value to its integer array index.
     * @param b Gamepad button value to convert.
     * @return Zero-based integer index corresponding to the gamepad button.
     */
    constexpr DOGint ToIndex(GamepadButton b) noexcept { return static_cast<DOGint>(b); }

    /**
     * @brief Converts a GamepadAxis enum value to its integer array index.
     * @param a Gamepad axis value to convert.
     * @return Zero-based integer index corresponding to the gamepad axis.
     */
    constexpr DOGint ToIndex(GamepadAxis a) noexcept { return static_cast<DOGint>(a); }

    // Util para los backends: first + offset dentro de un rango contiguo (A..Z, F1..F12, ...)
    /**
     * @brief Returns a Key offset from a base key within a contiguous key range.
     * @param first Base Key in the contiguous range (e.g. Key::A, Key::F1).
     * @param offset Positive integer offset from the base key.
     * @return Key value at first + offset.
     */
    constexpr Key OffsetKey(Key first, DOGint offset) noexcept
    {
        return static_cast<Key>(static_cast<DOGint>(first) + offset);
    }

    // ------------------------------------------------------------------
    // Bindings
    // ------------------------------------------------------------------
    struct KeyBinding { Key key = Key::Unknown; };
    struct MouseButtonBinding { MouseButton button = MouseButton::Left; };
    struct GamepadButtonBinding { GamepadButton button = GamepadButton::A; DOGint pad = kAnyGamepad; };
    struct GamepadAxisBinding { GamepadAxis axis = GamepadAxis::LeftX; DOGint pad = kAnyGamepad; DOGfloat scale = 1.0f; };
    struct KeyAxisBinding { Key negative = Key::Unknown; Key positive = Key::Unknown; };  // p.ej. A / D
    struct MouseAxisBinding { MouseAxis axis = MouseAxis::DeltaX; DOGfloat scale = 1.0f; };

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
    struct KeyEvent { Key key; KeyAction action; DOGint mods; };
    struct MouseButtonEvent { MouseButton button; KeyAction action; DOGint mods; };
    struct MouseMoveEvent { DOGdouble x; DOGdouble y; DOGdouble dx; DOGdouble dy; };   // posicion en pixeles + movimiento desde el evento anterior
    struct ScrollEvent { DOGdouble dx; DOGdouble dy; };
    struct CharEvent { char32_t codepoint; };
    struct GamepadEvent { DOGint pad; DOGbool connected; };                    // lo genera Input
    struct FocusEvent { DOGbool focused; };

    using InputEvent = std::variant<
        KeyEvent, MouseButtonEvent, MouseMoveEvent,
        ScrollEvent, CharEvent, GamepadEvent, FocusEvent>;

    // Estado "crudo" de un mando, ya normalizado por el backend (sin deadzone)
    struct GamepadRawState
    {
        std::array<DOGbool, kGamepadButtonCount> buttons{};
        std::array<DOGfloat, kGamepadAxisCount>  axes{};
    };

    namespace detail
    {
        // Botones con flags "pressed/released" por frame: no pierde un toque
        // rapido (press + release dentro del mismo frame).
        template <DOGsize N>
        struct ButtonSet
        {
            std::array<DOGbool, N> down{};
            std::array<DOGbool, N> pressed{};
            std::array<DOGbool, N> released{};

            /**
             * @brief Checks whether the given index is within the valid button range [0, N).
             * @param i Button index to validate.
             * @return True if the index is in bounds; false otherwise.
             */
            static constexpr DOGbool Valid(DOGint i) noexcept { return i >= 0 && static_cast<DOGsize>(i) < N; }

            /**
             * @brief Clears per-frame pressed and released edge flags for a new frame.
             */
            DOGvoid NewFrame() noexcept { pressed.fill(false); released.fill(false); }

            /**
             * @brief Marks a button as held down and sets its pressed flag on a rising edge.
             * @param i Button index to press.
             */
            DOGvoid Press(DOGint i) noexcept
            {
                if (!Valid(i) || down[i]) return;
                down[i] = true;
                pressed[i] = true;
            }

            /**
             * @brief Marks a button as released and sets its released flag on a falling edge.
             * @param i Button index to release.
             */
            DOGvoid Release(DOGint i) noexcept
            {
                if (!Valid(i) || !down[i]) return;
                down[i] = false;
                released[i] = true;
            }

            /**
             * @brief Releases all currently held buttons in the set.
             */
            DOGvoid ReleaseAll() noexcept
            {
                for (DOGint i = 0; i < static_cast<DOGint>(N); ++i) Release(i);
            }

            /**
             * @brief Checks whether the specified button is currently held down.
             * @param i Button index to query.
             * @return True if the button is valid and held down; false otherwise.
             */
            DOGbool IsDown(DOGint i) const noexcept { return Valid(i) && down[i]; }

            /**
             * @brief Checks whether the specified button was pressed during the current frame.
             * @param i Button index to query.
             * @return True if the button is valid and pressed this frame; false otherwise.
             */
            DOGbool IsPressed(DOGint i) const noexcept { return Valid(i) && pressed[i]; }

            /**
             * @brief Checks whether the specified button was released during the current frame.
             * @param i Button index to query.
             * @return True if the button is valid and released this frame; false otherwise.
             */
            DOGbool IsReleased(DOGint i) const noexcept { return Valid(i) && released[i]; }
        };

        // Hash transparente: permite buscar en unordered_map<std::string, ...> con string_view
        struct StringHash
        {
            using is_transparent = DOGvoid;

            /**
             * @brief Computes a hash value for a string_view key.
             * @param s String view to hash.
             * @return Hash value for the string view.
             */
            DOGsize operator()(std::string_view s) const noexcept { return std::hash<std::string_view>{}(s); }
        };
    } // namespace detail
} // namespace Dog
