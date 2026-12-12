#include "Core/DogEngine.h"

#include "HelloTriangleApp.h"

int main() {
	std::unique_ptr<HelloTriangleApp> hellApp = make_unique<HelloTriangleApp>();
	std::unique_ptr<DogEngine> pEngine = std::make_unique<DogEngine>();

	pEngine->Init();

	pEngine->Run(*hellApp);

	return 0;
}