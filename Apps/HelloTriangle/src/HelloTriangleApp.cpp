//#include <Core/DogEnginePCH.h>

#include "HelloTriangleApp.h"

DOGvoid HelloTriangleApp::Init() {
	LOG_INFO("Hello Triangle", "HelloTriangle init");

	pressAction = Input().CreateAction("pressAction");
	Input().Bind(pressAction, Dog::KeyBinding{ Dog::Key::C });
	Input().Bind(pressAction, Dog::MouseButtonBinding{ Dog::MouseButton::Right });
	Input().Bind(pressAction, Dog::GamepadButtonBinding{ Dog::GamepadButton::Y });
	Input().Bind(pressAction, Dog::GamepadAxisBinding{ Dog::GamepadAxis::RightY });
	
	downAction = Input().CreateAction("downAction");
	Input().Bind(downAction, Dog::KeyBinding{ Dog::Key::A });
	Input().Bind(downAction, Dog::MouseButtonBinding{ Dog::MouseButton::Left });
	Input().Bind(downAction, Dog::GamepadButtonBinding{ Dog::GamepadButton::RightThumb });
	Input().Bind(downAction, Dog::GamepadAxisBinding{ Dog::GamepadAxis::LeftX });
}

DOGvoid HelloTriangleApp::Update(DOGfloat elapsedTime) {
	InputManager();
}

DOGvoid HelloTriangleApp::Render() {

}

DOGvoid HelloTriangleApp::InputManager() {
	if (Input().IsActionPressed(pressAction)) {
		LOG_INFO("Hello Triangle", "pressAction triggered");
	}

	if (Input().IsActionDown(downAction)) {
		LOG_INFO("Hello Triangle", "downAction triggered");
	}
}
