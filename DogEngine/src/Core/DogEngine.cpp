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

	window = make_unique<DogWindow>();
	window->Init(engineDescriptor.window);

	timer = make_unique<DogFrameTimer>();
	timer->Init();
}

/**
* Runs the main loop of the engine, updating and rendering the application.
*/
DOGvoid DogEngine::Run(DogApp& app) {
	pApp = &app;

	pApp->SetInput(&window->GetInput());
	pApp->Init();

	while (window->IsRunning()) {
		Dog::FrameStep step = timer->Tick();

		Update(step.rawDt);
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