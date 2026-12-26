#pragma once
#ifndef DOG_WINDOW_H
#define DOG_WINDOW_H

#include "Common/DogLogger.h"
#include "Descriptor/EngineDescriptor.h"
#include "Input/DogInput.h"
#include "Input/DogSDL3InputBackend.h"

#include <SDL3/SDL.h>

/**
* @brief DogWindow represents a window created by Dog Engine. It is reponsible for creating the window,
* handling events and managing the input system.
* 
* The implementation is thinking to create a window using SDL3, GLFW or any other library.
* 
* @author César Himura
* @version 1.0
*
*/
class DogWindow {
public:
	/**
	 * @brief Default constructor. Creates an uninitialized DogWindow instance.
	 */
	DogWindow();

	/**
	 * @brief Destructor. Releases the SDL window and shuts down initialized SDL subsystems.
	 */
	~DogWindow();

	/**
	 * @brief Initializes SDL3, creates the Vulkan-compatible window, configures its icon and fullscreen state,
	 *        and sets up the input system with window/quit event handling.
	 * @param descriptor Window configuration descriptor (dimensions, fullscreen flag, window type, and icon path).
	 */
	DOGvoid Init(const Dog::Descriptor::Window& descriptor);

	/**
	 * @brief Destroys the SDL window, shuts down SDL if it was initialized, and resets the fullscreen flag.
	 */
	DOGvoid Release();

	/**
	 * @brief Resizes the window to the specified dimensions and updates stored windowed size when not fullscreen.
	 * @param width New window width in pixels (must be greater than 0).
	 * @param height New window height in pixels (must be greater than 0).
	 */
	DOGvoid Resize(DOGint width, DOGint height);

	/**
	 * @brief Toggles the window between windowed mode and fullscreen mode, saving and restoring windowed bounds.
	 */
	DOGvoid ToogleFullScreen();

	/**
	 * @brief Returns the underlying SDL window instance.
	 * @return Pointer to the SDL window, or nullptr if it is not initialized.
	 */
	SDL_Window* GetHWND() const { return window; }

	/**
	 * @brief Checks whether the window is still running and polls pending input and window events.
	 * @return True if the window is initialized and still active; false if closed or uninitialized.
	 */
	DOGbool IsRunning();

	/**
	 * @brief Returns a mutable reference to the window's input manager.
	 * @return Reference to the DogInput instance owned by this window.
	 */
	DogInput& GetInput() { return *input; }

	/**
	 * @brief Returns a read-only reference to the window's input manager.
	 * @return Const reference to the DogInput instance owned by this window.
	 */
	const DogInput& GetInput() const { return *input; }

private:
    SDL_Window* window = nullptr;
    Dog::Descriptor::Window descriptor;
	DOGint windowedX = 0;
	DOGint windowedY = 0;
    DOGint windowedWidth = descriptor.width;
	DOGint windowedHeight = descriptor.height;
    DOGbool sdlInitialized = false;
	DOGbool running = false;

	std::unique_ptr<DogInput> input = nullptr;
};

#endif
