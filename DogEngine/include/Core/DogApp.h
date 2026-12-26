#pragma once
#ifndef DOG_APP_H
#define DGG_APP_H

#include <Core/DogEnginePCH.h>

#include "Core/DogContext.h"
#include "Input/DogInput.h"

/**
* @brief Base class to create an application using the DogEngine.
* 
* @author César Himura 
* @version 1.0
*/
class DOG_API DogApp {
public:
	/**
	 * @brief Constructs a new DogApp instance.
	 */
	DogApp();

	/**
	 * @brief Virtual destructor. Cleans up derived application resources.
	 */
	virtual ~DogApp();

	/**
	 * @brief Releases engine references held by the application.
	 */
	virtual DOGvoid Release();

	/**
	 * @brief Initializes application-specific resources and state.
	 */
	virtual DOGvoid Init() = 0;

	/**
	 * @brief Updates application logic for the current frame.
	 * @param deltaTime Elapsed frame time in seconds.
	 */
	virtual DOGvoid Update(DOGfloat deltaTime) = 0;

	/**
	 * @brief Renders the current application frame.
	 */
	virtual DOGvoid Render() = 0;

	/**
	 * @brief Assigns the non-owning input manager pointer used by the application.
	 * @param input Pointer to the engine-managed DogInput instance.
	 */
	DOGvoid SetInput(DogInput* input) { this->input = input; }

	/**
	* @brief Set context of the engine.
	* @param context Pointer to the context. It is the gathered information by the engine frame-to-frame.
	*/
	DOGvoid SetContext(DogContext* context) { this->context = context; }

protected:
	DogInput* input = nullptr;

	DogContext* context = nullptr;

	/**
	 * @brief Returns a reference to the assigned input manager.
	 * @return Reference to the active DogInput instance.
	 */
	DogInput& Input();

	DogContext& Context();
};

#endif;
