#pragma once

namespace Engine
{
	class InputManager;
}

struct AstroInputState
{
	bool RotateLeftHeld;
	bool RotateRightHeld;
	bool FirePressed;
	bool BoostPressed;
};

/// Maps the current Engine input state to Astro's game-neutral actions. BoostPressed is
/// edge-triggered by the Engine's A+D chord query; the two component keys remain held inputs.
AstroInputState ReadAstroInput(const Engine::InputManager& input);
