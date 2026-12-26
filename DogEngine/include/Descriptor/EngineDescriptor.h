#pragma once
#ifndef ENGINE_DESCRIPTOR_H
#define ENGINE_DESCRIPTOR_H

#include <Core/DogEnginePCH.h>

#include <string>

namespace Dog {
	namespace Descriptor {
		enum class WindowType {
			SDL3
		};

		struct Window {
			DOGint width = 1280;
			DOGint height = 720;
			DOGbool isFullscreen = false;
			WindowType windowType = WindowType::SDL3;
			std::string icon = "Dog.png";
			DOGbool vSync = true;
		};

		/*
		* @brief Structure that describes the configuration of the engine.
		*/
		struct Engine {
			Window window;
			LogLevel logLevel = LogLevel::Info;
			DOGfloat maxSimDt = 0.05f; // Maximum simulation delta time in seconds.
		};
	}
}

#endif
