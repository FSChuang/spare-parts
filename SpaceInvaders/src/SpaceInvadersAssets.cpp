#include "SpaceInvadersAssets.h"

namespace SpaceInvaders
{
	Assets LoadAssets(Engine::Renderer& renderer, const std::string& directory)
	{
		return {
			renderer.LoadTexture(directory + "player_turret.png"),
			renderer.LoadTexture(directory + "invader_1.png"),
			renderer.LoadTexture(directory + "invader_2.png"),
			renderer.LoadTexture(directory + "projectile.png")
		};
	}
}
