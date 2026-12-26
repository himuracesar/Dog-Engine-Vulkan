#include <Core/DogEnginePCH.h>

#include "Core/DogEngine.h"

DogLogger DogEngine::logger{};

DogEngine::DogEngine() {

}

DogEngine::~DogEngine() {
	Release();
}

DOGvoid DogEngine::Release() {
	Log::SetGlobal(nullptr);
}

DOGvoid DogEngine::Init(Dog::Descriptor::Engine& engineDescriptor) {
    logger.SetLevel(engineDescriptor.logLevel);
	logger.AddSink(std::make_unique<ConsoleSink>());
	logger.AddSink(std::make_unique<FileSink>("DogEngine.log"));

	auto ring = std::make_unique<RingBufferSink>(128);
	const RingBufferSink* overlayLines = ring.get();
	logger.AddSink(std::move(ring));

	Log::SetGlobal(&logger);

	window = std::make_unique<DogWindow>();
	window->Init(engineDescriptor.window);

   renderer = std::make_unique<DogRenderer>();
	if (!renderer->Init(window->GetHWND(), true)) {
		LOG_FATAL("Vulkan", "It was not possible to initialize DogRenderer: {}", renderer->LastError());
	}

	timer = std::make_unique<DogFrameTimer>();
	timer->Init();

	context = std::make_unique<DogContext>(DogContext{ frameStep, *renderer });
}

/**
* Runs the main loop of the engine, updating and rendering the application.
*/
DOGvoid DogEngine::Run(DogApp& app) {
	pApp = &app;

	pApp->SetInput(&window->GetInput());
	pApp->SetContext(context.get());
	pApp->Init();

	while (window->IsRunning()) {
		frameStep = timer->Tick();

		Update(frameStep.rawDt);
		Render();
	}

	pApp = nullptr;
}

/**
* Update the application logic and send the keyboard, mouse and joystick events to the application.
*/
DOGvoid DogEngine::Update(DOGfloat deltaTime) {
	pApp->Update(deltaTime);
}

/**
* Draw the graphics on the screen.
*/
DOGvoid DogEngine::Render() {
	pApp->Render();
}