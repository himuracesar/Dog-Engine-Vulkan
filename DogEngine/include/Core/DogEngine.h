#pragma once
#ifndef DOG_ENGINE_H
#define DOG_ENGINE_H

#include "Common/Logger.h"
#include "Core/DogApp.h"
#include "Core/DogWindow.h"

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
	DOGvoid Init(/*DogEngineDescriptor::EngineDescriptor engineDescriptor*/);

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
	DOGvoid Update();

	/**
	* Draw the graphics on the screen.
	*/
	DOGvoid Render();

	/**
	* Regresa la cantidad de frames que se estan rendereando por segundo
	*/
	//DOGfloat GetFPS();
private:
	static Logger logger;

	unique_ptr<DogWindow> window = nullptr;
	DogApp* pApp = nullptr;
};

#endif