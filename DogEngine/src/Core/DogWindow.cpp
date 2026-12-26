#include <Core/DogEnginePCH.h>

#include "Core/DogWindow.h"

/**
 * @brief Default constructor. Creates an uninitialized DogWindow instance.
 */
DogWindow::DogWindow() {
}

/**
 * @brief Destructor. Releases the SDL window and shuts down initialized SDL subsystems.
 */
DogWindow::~DogWindow() {
	Release();
}

/**
 * @brief Initializes SDL3, creates the Vulkan-compatible window, configures its icon and fullscreen state,
 *        and sets up the input system with window/quit event handling.
 * @param descriptor Window configuration descriptor (dimensions, fullscreen flag, window type, and icon path).
 */
DOGvoid DogWindow::Init(const Dog::Descriptor::Window& descriptor) {
	if (window != nullptr) {
		return;
	}

	this->descriptor = descriptor;

	if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
		LOG_FATAL("Window", "It was not possible to initialize SDL3: {}", SDL_GetError());
		return;
	}

	sdlInitialized = true;
	window = SDL_CreateWindow("Dog Engine", this->descriptor.width, this->descriptor.height, SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE);
	if (window == nullptr) {
		LOG_FATAL("Window", "It was not possible to create the SDL3 window: {}", SDL_GetError());
		Release();
		return;
	}

	if (!this->descriptor.icon.empty()) {
		SDL_Surface* icon = SDL_LoadSurface(this->descriptor.icon.c_str());
		if (icon == nullptr) {
			LOG_WARN("Window", "It was not possible to load the window icon: {}", SDL_GetError());
		}
		else {
			if (!SDL_SetWindowIcon(window, icon)) {
				LOG_WARN("Window", "It was not possible to set the window icon: {}", SDL_GetError());
			}
			SDL_DestroySurface(icon);
		}
	}

	SDL_GetWindowPosition(window, &windowedX, &windowedY);
	windowedWidth = this->descriptor.width;
	windowedHeight = this->descriptor.height;

	if (this->descriptor.isFullscreen && !SDL_SetWindowFullscreen(window, true)) {
		LOG_WARN("Window", "It was not possible to enable fullscreen mode: {}", SDL_GetError());
	}

	running = true;

	std::unique_ptr<DogSDL3InputBackend> backend = std::make_unique<DogSDL3InputBackend>(window);
	backend->SetEventPassthrough([&](const SDL_Event& event) {
		if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
			running = false;
			return;
		}

		if (event.type == SDL_EVENT_WINDOW_RESIZED && event.window.windowID == SDL_GetWindowID(window)) {
         SDL_GetWindowSize(window, &this->descriptor.width, &this->descriptor.height);

            if (!this->descriptor.isFullscreen) {
				windowedWidth = this->descriptor.width;
				windowedHeight = this->descriptor.height;
			}
		}
	});

	input = std::make_unique<DogInput>(std::move(backend));
	input->LoadGamepadMappings("gamecontrollerdb.txt");
}

/**
 * @brief Destroys the SDL window, shuts down SDL if it was initialized, and resets the fullscreen flag.
 */
DOGvoid DogWindow::Release() {
	if (window != nullptr) {
		SDL_DestroyWindow(window);
		window = nullptr;
	}

  if (sdlInitialized) {
		SDL_Quit();
		sdlInitialized = false;
	}

   descriptor.isFullscreen = false;
}

/**
 * @brief Resizes the window to the specified dimensions and updates stored windowed size when not fullscreen.
 * @param width New window width in pixels (must be greater than 0).
 * @param height New window height in pixels (must be greater than 0).
 */
DOGvoid DogWindow::Resize(DOGint width, DOGint height) {
	if (window == nullptr || width <= 0 || height <= 0) {
		LOG_WARN("Window", "It was not possible to resize the window");
		return;
	}

   if (!SDL_SetWindowSize(window, width, height)) {
		LOG_WARN("Window", "It was not possible to resize the window: {}", SDL_GetError());
		return;
	}

    this->descriptor.width = width;
	this->descriptor.height = height;

    if (!descriptor.isFullscreen) {
		windowedWidth = width;
		windowedHeight = height;
	}
}

/**
 * @brief Toggles the window between windowed mode and fullscreen mode, saving and restoring windowed bounds.
 */
DOGvoid DogWindow::ToogleFullScreen() {
	if (window == nullptr) {
		LOG_WARN("Window", "It was not possible to toogle fullscreen/windowed the window");
		return;
	}

    if (!descriptor.isFullscreen) {
		SDL_GetWindowPosition(window, &windowedX, &windowedY);
		SDL_GetWindowSize(window, &windowedWidth, &windowedHeight);

		if (!SDL_SetWindowFullscreen(window, true)) {
			LOG_WARN("Window", "It was not possible to enable fullscreen mode: {}", SDL_GetError());
			return;
		}

     SDL_GetWindowSize(window, &descriptor.width, &descriptor.height);
		descriptor.isFullscreen = true;
		return;
	}

	if (!SDL_SetWindowFullscreen(window, false)) {
		LOG_WARN("Window", "It was not possible to disable fullscreen mode: {}", SDL_GetError());
		return;
	}

	SDL_SetWindowPosition(window, windowedX, windowedY);
	SDL_SetWindowSize(window, windowedWidth, windowedHeight);
	descriptor.width = windowedWidth;
	descriptor.height = windowedHeight;
	descriptor.isFullscreen = false;
}

/**
 * @brief Checks whether the window is still running and polls pending input and window events.
 * @return True if the window is initialized and still active; false if closed or uninitialized.
 */
DOGbool DogWindow::IsRunning() {
	if (!running || window == nullptr) {
		return false;
	}

	input->Poll();

	return true;
}

