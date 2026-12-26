#pragma once
#ifndef DOG_ENGINE_H
#define DOG_ENGINE_H

#include "Common/DogFrameTimer.h"
#include "Common/DogLogger.h"
#include "Core/DogApp.h"
#include "Core/DogContext.h"
#include "Core/DogWindow.h"
#include "Descriptor/EngineDescriptor.h"
#include "Graphics/DogRenderer.h"

class DOG_API DogEngine {
public:
	/**
	* Default constructor.
	*/
	DogEngine();

	/**
	* Default destructor.
	*/
	virtual ~DogEngine();

	/**
	* Initiliaze all the components of the engine.
	*/
	DOGvoid Init(Dog::Descriptor::Engine& engineDescriptor);

	/**
	* Release all the components of the engine.
	*/
	DOGvoid Release();

	/**
	* Runs the main loop of the engine, updating and rendering the application.
	*/
	DOGvoid Run(DogApp& app);

	/**
	* Update the application logic and send the keyboard, mouse and joystick events to the application.
	*/
	DOGvoid Update(DOGfloat deltaTime);

	/**
	* Draw the graphics on the screen.
	*/
	DOGvoid Render();

private:
	static DogLogger logger;

	std::unique_ptr<DogWindow> window = nullptr;
	std::unique_ptr<DogFrameTimer> timer = nullptr;
	std::unique_ptr<DogRenderer> renderer = nullptr;
	std::unique_ptr<DogContext> context = nullptr;

	DogApp* pApp = nullptr;

	Dog::FrameStep frameStep;
};

#endif