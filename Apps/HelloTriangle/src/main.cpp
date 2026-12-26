#include "Core/DogEngine.h"

#include "Descriptor/EngineDescriptor.h"

#include "HelloTriangleApp.h"

int main() {
	std::unique_ptr<HelloTriangleApp> hellApp = std::make_unique<HelloTriangleApp>();
	std::unique_ptr<DogEngine> pEngine = std::make_unique<DogEngine>();

	Dog::Descriptor::Engine engineDescriptor;
	engineDescriptor.window.width = 1280;
	engineDescriptor.window.height = 720;
	engineDescriptor.window.isFullscreen = false;
	engineDescriptor.window.windowType = Dog::Descriptor::WindowType::SDL3;
	engineDescriptor.logLevel = LogLevel::Info;
	engineDescriptor.maxSimDt = 0.05f;

	pEngine->Init(engineDescriptor);

	pEngine->Run(*hellApp);

	return 0;
}