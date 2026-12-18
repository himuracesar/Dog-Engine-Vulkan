#pragma once

// InputBackend.h - Interfaz entre Input y la biblioteca de ventana (GLFW, SDL3, ...).
//
// Un backend se encarga de TODO lo especifico de la biblioteca:
//  - bombear los eventos del sistema operativo y traducirlos a InputEvent normalizados
//  - convertir teclas/botones nativos a Key/MouseButton/GamepadButton
//  - leer el estado de los mandos y normalizarlo (sticks arriba = +1, gatillos 0..1)
//  - cambiar el modo del cursor

#include "DogInputTypes.h"

#include <memory>
#include <string>
#include <vector>
#include <filesystem>

/**
* @brief Interface for platform-specific inputs backends (GLFW, SDL3, etc.), responsible for polling
*        OS events, normalizing input events and providing gamepad state.
* 
* @author Claude
* @version 1.0
*/
class IDogInputBackend
{
public:
    /**
     * @brief Virtual destructor for the input backend interface.
     */
    virtual ~IDogInputBackend() = default;

    // Procesa los eventos pendientes de la ventana (glfwPollEvents / SDL_PollEvent)
    // y AÑADE a 'out' los eventos normalizados, en orden.
    /**
     * @brief Polls pending OS/window events and appends normalized InputEvent items to out in order.
     * @param out Output vector where normalized events are appended.
     */
    virtual DOGvoid PumpEvents(std::vector<Dog::InputEvent>& out) = 0;

    // Estado del mando en el slot 0..kMaxGamepads-1. Devuelve false si no hay mando.
    /**
     * @brief Reads the current normalized raw state of the gamepad in the given slot.
     * @param slot Gamepad slot index in the range [0, kMaxGamepads - 1].
     * @param out Output structure filled with the gamepad's button and axis state.
     * @return True if a gamepad is present in the slot; false otherwise.
     */
    virtual DOGbool ReadGamepad(DOGint slot, Dog::GamepadRawState& out) = 0;

    /**
     * @brief Returns the human-readable name of the gamepad in the specified slot.
     * @param slot Gamepad slot index in the range [0, kMaxGamepads - 1].
     * @return Gamepad name string, or an empty string if no gamepad is connected.
     */
    virtual std::string GamepadName(DOGint slot) const = 0;

    /**
     * @brief Sets the cursor visibility and capture mode for the window.
     * @param mode Target cursor mode (Normal, Hidden, or Locked).
     */
    virtual DOGvoid SetCursorMode(Dog::CursorMode mode) = 0;

    /**
     * @brief Queries the current mouse cursor position in window pixel coordinates.
     * @param x Output parameter receiving the horizontal cursor position.
     * @param y Output parameter receiving the vertical cursor position.
     */
    virtual DOGvoid QueryMousePosition(DOGdouble& x, DOGdouble& y) const = 0;

    // Carga mapeos de gamepad desde un archivo con formato gamecontrollerdb.txt.
    // Devuelve false si el archivo no existe o no se pudo cargar (no es un error grave).
    /**
     * @brief Loads gamepad mappings from a file in gamecontrollerdb.txt format.
     * @param file Path to the mappings file.
     * @return True if the mappings were loaded; false if the file does not exist or failed to load.
     */
    virtual DOGbool LoadGamepadMappings(const std::filesystem::path& file) = 0;

    // Vibracion (opcional): por defecto un backend no la soporta y devuelve false.
    // Intensidades 0..1; durationMs = 0 detiene la vibracion.
    /**
     * @brief Checks whether the gamepad in the given slot supports rumble feedback.
     * @param slot Gamepad slot index.
     * @return True if rumble is supported; false otherwise.
     */
    virtual DOGbool SupportsRumble(DOGint /*slot*/) const { return false; }

    /**
     * @brief Triggers motor rumble on the gamepad in the given slot.
     * @param slot Gamepad slot index.
     * @param low Low-frequency motor intensity in [0, 1].
     * @param high High-frequency motor intensity in [0, 1].
     * @param durationMs Vibration duration in milliseconds (0 stops vibration).
     * @return True if the rumble request was accepted; false otherwise.
     */
    virtual DOGbool Rumble(DOGint /*slot*/, DOGfloat /*low*/, DOGfloat /*high*/, DOGuint /*durationMs*/) { return false; }

    /**
     * @brief Triggers trigger-motor rumble on the gamepad in the given slot.
     * @param slot Gamepad slot index.
     * @param left Left trigger motor intensity in [0, 1].
     * @param right Right trigger motor intensity in [0, 1].
     * @param durationMs Vibration duration in milliseconds (0 stops vibration).
     * @return True if the trigger rumble request was accepted; false otherwise.
     */
    virtual DOGbool RumbleTriggers(DOGint /*slot*/, DOGfloat /*left*/, DOGfloat /*right*/, DOGuint /*durationMs*/) { return false; }
};