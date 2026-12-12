#include <Core/DogEnginePCH.h>

#include "Core/DogApp.h"

DogApp::DogApp() {

}

DogApp::~DogApp() {

}

DogInput& DogApp::Input() {
	assert(input != nullptr);

	return *input;
}

DOGvoid DogApp::Release() {
	input = nullptr;
}