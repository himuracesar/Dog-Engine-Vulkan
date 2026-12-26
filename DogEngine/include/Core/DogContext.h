#pragma once
#ifndef DOG_CONTEXT_H
#define DOG_CONTEXT_H

#include "Common/DogFrameMetrics.h"
#include "Graphics/DogRenderer.h"

/**
* Context of the engine, contaning references to different components of the engine.
* This context is passed to the application.
*/
struct DogContext
{
	Dog::FrameStep& frameStep;
	DogRenderer& renderer;   // referencias no propietarias
};

#endif