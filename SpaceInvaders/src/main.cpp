#include "Engine/Core/Application.h"

#include "ArcadeGame.h"
#include "SpaceInvadersAssets.h"
#include "SpaceInvadersRules.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <cstdio>
#include <exception>
#include <string>

int main(int, char**)
{
	try
	{
		Engine::Application application({ "Space Invaders", static_cast<int>(SpaceInvaders::ScreenWidth),
		                                  static_cast<int>(SpaceInvaders::ScreenHeight) });
		application.GetRenderer().SetClearColor({ 2, 7, 18, 255 });

		const char* basePath = SDL_GetBasePath();
		const std::string assetDirectory = std::string(basePath != nullptr ? basePath : "") +
		                                   "space_invaders_assets/";
		SpaceInvaders::ArcadeGame game(
		    [&application] { return application.GetGameTimeline().GetTime(); },
		    SpaceInvaders::LoadAssets(application.GetRenderer(), assetDirectory));

		application.Run(
		    [&game](Engine::InputManager& input, float deltaTime) { game.Update(input, deltaTime); },
		    [&game](Engine::Renderer& renderer) { game.Render(renderer); });
	}
	catch (const std::exception& error)
	{
		std::fprintf(stderr, "Space Invaders could not start: %s\n", error.what());
		return 1;
	}
	return 0;
}
