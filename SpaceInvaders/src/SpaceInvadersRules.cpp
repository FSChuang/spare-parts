#include "SpaceInvadersRules.h"

#include <algorithm>

namespace SpaceInvaders
{
	bool Intersects(Engine::Vector2 aPosition, Engine::Vector2 aSize,
	                Engine::Vector2 bPosition, Engine::Vector2 bSize)
	{
		return aPosition.X < bPosition.X + bSize.X &&
		       aPosition.X + aSize.X > bPosition.X &&
		       aPosition.Y < bPosition.Y + bSize.Y &&
		       aPosition.Y + aSize.Y > bPosition.Y;
	}

	bool AdvanceFormation(const std::vector<Invader*>& invaders, float deltaTime, float& direction)
	{
		if (invaders.empty() || deltaTime <= 0.0f)
		{
			return false;
		}

		const float movement = direction * FormationSpeed * deltaTime;
		const bool crossesBoundary = std::any_of(
		    invaders.begin(), invaders.end(),
		    [movement](const Invader* invader)
		    {
			    const float projectedLeft = invader->Position.X + movement;
			    const float projectedRight = projectedLeft + invader->Size.X;
			    return projectedLeft < FormationLeftBound || projectedRight > FormationRightBound;
		    });

		if (crossesBoundary)
		{
			direction = -direction;
			for (Invader* invader : invaders)
			{
				invader->Position.Y += FormationDrop;
			}
			return true;
		}

		for (Invader* invader : invaders)
		{
			invader->Position.X += movement;
		}
		return false;
	}

	bool ReachedDangerLine(const std::vector<Invader*>& invaders)
	{
		return std::any_of(invaders.begin(), invaders.end(), [](const Invader* invader)
		{
			return invader->Position.Y + invader->Size.Y >= DangerLineY;
		});
	}
}
