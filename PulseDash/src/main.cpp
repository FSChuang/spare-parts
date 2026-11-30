#include "Engine/Core/Application.h"

#include "PulseDashAssets.h"
#include "PulseDashGame.h"
#include "PulseDashRules.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <cstdio>
#include <exception>
#include <string>

int main(int, char**)
{
	try
	{
		Engine::Application application({ "Pulse Dash", static_cast<int>(PulseDash::ScreenWidth),
		                                  static_cast<int>(PulseDash::ScreenHeight) });
		application.GetRenderer().SetClearColor({ 7, 8, 30, 255 });

		const char* basePath = SDL_GetBasePath();
		const std::string assetDirectory = std::string(basePath != nullptr ? basePath : "") + "pulse_dash_assets/";
		PulseDash::Assets assets = PulseDash::LoadAssets(application.GetRenderer(), assetDirectory);
		PulseDash::Game game([&application] { return application.GetGameTimeline().GetTime(); }, assets);

		application.Run(
		    [&game](Engine::InputManager& input, float deltaTime) { game.Update(input, deltaTime); },
		    [&game](Engine::Renderer& renderer) { game.Render(renderer); });
	}
	catch (const std::exception& error)
	{
		std::fprintf(stderr, "Pulse Dash could not start: %s\n", error.what());
		return 1;
	}
	return 0;
}
