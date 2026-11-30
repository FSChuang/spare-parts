#include "AstroInput.h"

#include "Engine/Input/InputManager.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_scancode.h>

#include <array>
#include <cstdio>

namespace
{
	int g_Checks = 0;
	int g_Failures = 0;
	std::array<bool, SDL_SCANCODE_COUNT> g_KeyboardState{};

	void Check(bool condition, const char* name)
	{
		++g_Checks;
		if (condition)
		{
			std::printf("[PASS] %s\n", name);
		}
		else
		{
			std::printf("[FAIL] %s\n", name);
			++g_Failures;
		}
	}

	SDL_Event KeyEvent(std::uint32_t type, SDL_Scancode key)
	{
		SDL_Event event{};
		event.type = type;
		event.key.scancode = key;
		return event;
	}

	void Press(Engine::InputManager& input, SDL_Scancode key)
	{
		g_KeyboardState[key] = true;
		input.ProcessEvent(KeyEvent(SDL_EVENT_KEY_DOWN, key));
	}

	void Release(Engine::InputManager& input, SDL_Scancode key)
	{
		g_KeyboardState[key] = false;
		input.ProcessEvent(KeyEvent(SDL_EVENT_KEY_UP, key));
	}

	void ResetKeyboard()
	{
		g_KeyboardState.fill(false);
	}
}

extern "C" const bool* SDL_GetKeyboardState(int* keyCount)
{
	if (keyCount != nullptr)
	{
		*keyCount = SDL_SCANCODE_COUNT;
	}
	return g_KeyboardState.data();
}

int main()
{
	{
		ResetKeyboard();
		Engine::InputManager input;
		Press(input, SDL_SCANCODE_A);
		const AstroInputState state = ReadAstroInput(input);
		Check(state.RotateLeftHeld && !state.RotateRightHeld, "ChordInput_AAloneKeepsLeftComponent");
		Check(!state.BoostPressed, "ChordInput_AAloneDoesNotBoost");
	}
	{
		ResetKeyboard();
		Engine::InputManager input;
		Press(input, SDL_SCANCODE_D);
		const AstroInputState state = ReadAstroInput(input);
		Check(!state.RotateLeftHeld && state.RotateRightHeld, "ChordInput_DAloneKeepsRightComponent");
		Check(!state.BoostPressed, "ChordInput_DAloneDoesNotBoost");
	}
	{
		ResetKeyboard();
		Engine::InputManager input;
		Press(input, SDL_SCANCODE_A);
		Press(input, SDL_SCANCODE_D);
		AstroInputState state = ReadAstroInput(input);
		Check(state.RotateLeftHeld && state.RotateRightHeld, "ChordInput_SameFrameKeepsBothComponents");
		Check(state.BoostPressed, "ChordInput_SameFrameADBoostsOnce");
		input.Update();
		state = ReadAstroInput(input);
		Check(!state.BoostPressed, "ChordInput_HeldChordDoesNotRetrigger");
	}
	{
		ResetKeyboard();
		Engine::InputManager input;
		Press(input, SDL_SCANCODE_A);
		input.Update();
		Press(input, SDL_SCANCODE_D);
		Check(ReadAstroInput(input).BoostPressed, "ChordInput_AHeldThenDBoosts");
	}
	{
		ResetKeyboard();
		Engine::InputManager input;
		Press(input, SDL_SCANCODE_D);
		input.Update();
		Press(input, SDL_SCANCODE_A);
		Check(ReadAstroInput(input).BoostPressed, "ChordInput_DHeldThenABoosts");
		input.Update();
		Release(input, SDL_SCANCODE_A);
		input.Update();
		Press(input, SDL_SCANCODE_A);
		Check(ReadAstroInput(input).BoostPressed, "ChordInput_BreakAndReformBoostsAgain");
	}
	{
		ResetKeyboard();
		Engine::InputManager input;
		Press(input, SDL_SCANCODE_SPACE);
		Check(ReadAstroInput(input).FirePressed, "ChordInput_SpaceStillMapsToFire");
	}

	std::printf("\n%d checks: %s\n", g_Checks, g_Failures == 0 ? "all passed." : "some FAILED.");
	return g_Failures == 0 ? 0 : 1;
}
