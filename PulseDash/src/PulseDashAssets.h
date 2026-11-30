#pragma once

#include "Engine/Renderer/Renderer.h"

#include <string>

namespace PulseDash
{
	struct Assets
	{
		Engine::TextureId Player;
		Engine::TextureId Ground;
		Engine::TextureId Block;
		Engine::TextureId Spike;
		Engine::TextureId JumpPad;
		Engine::TextureId FinishPortal;
	};

	Assets LoadAssets(Engine::Renderer& renderer, const std::string& directory);
}
