#pragma once
#ifndef HELLO_TRIANGLE_APP_H
#define HELLO_TRIANGLE_APP_H

#include "Common/DogLogger.h"

#include <Core/DogEnginePCH.h>
#include "Core/DogApp.h"

class HelloTriangleApp : public DogApp {
public:
    HelloTriangleApp() = default;
    ~HelloTriangleApp() override = default;

    DOGvoid Init() override;
    DOGvoid Update(DOGfloat deltTime) override;
    DOGvoid Render() override;

private:
    DOGvoid InputManager();

    Dog::ActionId pressAction;
    Dog::ActionId downAction;
};

#endif
