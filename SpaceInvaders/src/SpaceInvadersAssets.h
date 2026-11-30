#pragma once

#include "Engine/Renderer/Renderer.h"

#include <string>

namespace SpaceInvaders
{
	struct Assets
	{
		Engine::TextureId Player;
		Engine::TextureId InvaderOne;
		Engine::TextureId InvaderTwo;
		Engine::TextureId Projectile;
	};

	Assets LoadAssets(Engine::Renderer& renderer, const std::string& directory);
}
