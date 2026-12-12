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

class IDogInputBackend
{
public:
    virtual ~IDogInputBackend() = default;

    // Procesa los eventos pendientes de la ventana (glfwPollEvents / SDL_PollEvent)
    // y AÑADE a 'out' los eventos normalizados, en orden.
    virtual void PumpEvents(std::vector<Dog::InputEvent>& out) = 0;

    // Estado del mando en el slot 0..kMaxGamepads-1. Devuelve false si no hay mando.
    virtual bool        ReadGamepad(int slot, Dog::GamepadRawState& out) = 0;
    virtual std::string GamepadName(int slot) const = 0;

    virtual void SetCursorMode(Dog::CursorMode mode) = 0;
    virtual void QueryMousePosition(double& x, double& y) const = 0;

    // Carga mapeos de gamepad desde un archivo con formato gamecontrollerdb.txt.
    // Devuelve false si el archivo no existe o no se pudo cargar (no es un error grave).
    virtual bool LoadGamepadMappings(const std::filesystem::path& file) = 0;
};
