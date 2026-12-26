//#include <Core/DogEnginePCH.h>

#include "HelloTriangleApp.h"

DOGvoid HelloTriangleApp::Init() {
	LOG_INFO("Hello Triangle", "HelloTriangle init");

	pressAction = Input().CreateAction("pressAction");
	Input().Bind(pressAction, Dog::KeyBinding{ Dog::Key::C });
	Input().Bind(pressAction, Dog::MouseButtonBinding{ Dog::MouseButton::Right });
	Input().Bind(pressAction, Dog::GamepadButtonBinding{ Dog::GamepadButton::Y, 1 });
	Input().Bind(pressAction, Dog::GamepadButtonBinding{ Dog::GamepadButton::A, 0 });
	Input().Bind(pressAction, Dog::GamepadAxisBinding{ Dog::GamepadAxis::RightY, 1 });
	
	downAction = Input().CreateAction("downAction");
	Input().Bind(downAction, Dog::KeyBinding{ Dog::Key::A });
	Input().Bind(downAction, Dog::MouseButtonBinding{ Dog::MouseButton::Left });
	Input().Bind(downAction, Dog::GamepadButtonBinding{ Dog::GamepadButton::RightThumb, 0 });
	Input().Bind(downAction, Dog::GamepadButtonBinding{ Dog::GamepadButton::LeftThumb, 1 });
	Input().Bind(downAction, Dog::GamepadAxisBinding{ Dog::GamepadAxis::LeftX });
}

DOGvoid HelloTriangleApp::Update(DOGfloat deltaTime) {
	InputManager();
	
	//LOG_INFO("Hello Triangle", "avgMs:: {}", Context().frameStep.avgMs);
}

DOGvoid HelloTriangleApp::Render() {
	Dog::FrameContext frame;
	if (Context().renderer.BeginFrame(frame))
	{
		Context().renderer.BeginRendering(frame);
		// vkCmdBindPipeline(...); 
			vkCmdDraw(frame.cmd, 3, 1, 0, 0);
		Context().renderer.EndRendering(frame);
		Context().renderer.EndFrame(frame);
	}
}

DOGvoid HelloTriangleApp::InputManager() {
	if (Input().IsActionPressed(pressAction)) {
		LOG_INFO("Hello Triangle", "pressAction triggered");

		if (Input().GamepadSupportsRumble(0))
		{
			// motores de baja y alta frecuencia: 60 % y 30 % durante 200 ms
			Input().SetGamepadRumble(0, 0.6f, 0.3f, 200);

			// motores de los gatillos (Xbox One/Series), si el mando los tiene
			Input().SetGamepadTriggerRumble(0, 1.0f, 0.0f, 150);
		}

		//Input().StopGamepadRumble();                 // detiene todos los mandos
		//Input().SetRumbleIntensity(0.5f);            // opción de accesibilidad: 0 = sin vibración
	}

	if (Input().IsActionDown(downAction)) {
		LOG_INFO("Hello Triangle", "downAction triggered");
	}
}
