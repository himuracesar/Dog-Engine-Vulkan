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
			string icon = "Dog.png";
		};
	}
}

#endif
