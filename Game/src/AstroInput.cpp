#include "AstroInput.h"

#include "Engine/Input/InputManager.h"

#include <SDL3/SDL_scancode.h>

AstroInputState ReadAstroInput(const Engine::InputManager& input)
{
	return {
		input.IsKeyPressed(SDL_SCANCODE_A) || input.IsKeyPressed(SDL_SCANCODE_LEFT),
		input.IsKeyPressed(SDL_SCANCODE_D) || input.IsKeyPressed(SDL_SCANCODE_RIGHT),
		input.IsKeyJustPressed(SDL_SCANCODE_SPACE),
		input.IsChordJustPressed({ SDL_SCANCODE_A, SDL_SCANCODE_D })
	};
}
