#include <Core/DogEnginePCH.h>

#include "Core/DogApp.h"

/**
 * @brief Constructs a new DogApp instance.
 */
DogApp::DogApp() {

}

/**
 * @brief Destroys the DogApp instance.
 */
DogApp::~DogApp() {

}

/**
 * @brief Returns a reference to the assigned input manager.
 * @return Reference to the active DogInput instance.
 */
DogInput& DogApp::Input() {
	assert(input != nullptr);

	return *input;
}

/**
* @brief Returns a reference to the assigned context.
* @return Reference to the context of the engine.
*/
DogContext& DogApp::Context() {
	assert(context != nullptr);

	return *context;
}

/**
 * @brief Clears the non-owning input manager pointer held by the application.
 */
DOGvoid DogApp::Release() {
	input = nullptr;
}