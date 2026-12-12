#include <Core/DogEnginePCH.h>

#include "Core/DogEngine.h"

Logger DogEngine::logger{};

DogEngine::DogEngine() {

}

DogEngine::~DogEngine() {
	Release();
}

DOGvoid DogEngine::Release() {
	Log::SetGlobal(nullptr);
}

DOGvoid DogEngine::Init() {
    logger.SetLevel(LogLevel::Info);
	logger.AddSink(std::make_unique<ConsoleSink>());
	logger.AddSink(std::make_unique<FileSink>("DogEngine.log"));

	auto ring = std::make_unique<RingBufferSink>(128);
	const RingBufferSink* overlayLines = ring.get();
	logger.AddSink(std::move(ring));

	Log::SetGlobal(&logger);

	window = make_unique<DogWindow>();
	window->Init(Dog::Descriptor::Window{});
}

/**
* Runs the main loop of the engine, updating and rendering the application.
*/
DOGvoid DogEngine::Run(DogApp& app) {
	pApp = &app;

	pApp->SetInput(&window->GetInput());
	pApp->Init();

	while (window->IsRunning()) {
		Update();
		Render();
	}

	pApp = nullptr;
}

/**
* Update the application logic and send the keyboard, mouse and joystick events to the application.
*/
DOGvoid DogEngine::Update() {
	pApp->Update(1.0f);
}

/**
* Draw the graphics on the screen.
*/
DOGvoid DogEngine::Render() {
	pApp->Render();
}