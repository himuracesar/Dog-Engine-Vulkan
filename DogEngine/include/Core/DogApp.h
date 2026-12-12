#pragma once
#ifndef DOG_APP_H
#define DGG_APP_H

#include <Core/DogEnginePCH.h>
#include "Input/DogInput.h"

/**
* @brief Base class to create an application using the DogEngine.
* 
* @author César Himura 
* @version 1.0
*/
class DOG_API DogApp {
public:
	DogApp();
	virtual ~DogApp();

	virtual DOGvoid Release();

	virtual DOGvoid Init() = 0;
	
	virtual DOGvoid Update(DOGfloat elapsedTime) = 0;
	
	virtual DOGvoid Render() = 0;

	DOGvoid SetInput(DogInput* input) { this->input = input; }

protected:
	DogInput* input = nullptr;

	DogInput& Input();
};

#endif;
