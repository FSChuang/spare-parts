#include "PulseDashAssets.h"

namespace PulseDash
{
	Assets LoadAssets(Engine::Renderer& renderer, const std::string& directory)
	{
		return {
			renderer.LoadTexture(directory + "player_cube.png"),
			renderer.LoadTexture(directory + "ground_tile.png"),
			renderer.LoadTexture(directory + "block_tile.png"),
			renderer.LoadTexture(directory + "spike.png"),
			renderer.LoadTexture(directory + "jump_pad.png"),
			renderer.LoadTexture(directory + "finish_portal.png")
		};
	}
}
