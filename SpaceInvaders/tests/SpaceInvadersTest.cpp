#include "EntityPools.h"
#include "SpaceInvadersGame.h"
#include "SpaceInvadersRules.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

namespace
{
	int Checks = 0;

	void Check(bool condition, const std::string& message)
	{
		++Checks;
		if (!condition)
		{
			std::cerr << "FAIL: " << message << '\n';
			std::exit(1);
		}
	}

	bool Near(float actual, float expected, float tolerance = 0.01f)
	{
		return std::fabs(actual - expected) <= tolerance;
	}

	void TestFormation()
	{
		SpaceInvaders::InvaderField field;
		field.Populate({});
		Check(field.Live().size() == 27, "default formation has three rows and nine columns");
		Check(field.Used() == 27, "initial formation consumes 27 pool slots");
		Check(field.Capacity() == SpaceInvaders::InvaderPoolCapacity, "invader pool has fixed capacity");
		Check(field.Live().front()->Row == 0 && field.Live().front()->Column == 0,
		      "formation records first row and column");
		Check(field.Live().back()->Row == 2 && field.Live().back()->Column == 8,
		      "formation records final row and column");
		Check(field.Live().front()->Position.X >= SpaceInvaders::FormationLeftBound,
		      "initial formation begins inside left bound");
		Check(field.Live().back()->Position.X + field.Live().back()->Size.X <= SpaceInvaders::FormationRightBound,
		      "initial formation ends inside right bound");

		const float firstX = field.Live()[0]->Position.X;
		const float secondX = field.Live()[1]->Position.X;
		const float firstY = field.Live()[0]->Position.Y;
		float direction = 1.0f;
		Check(!SpaceInvaders::AdvanceFormation(field.Live(), 0.5f, direction),
		      "formation moves horizontally before a boundary");
		Check(Near(field.Live()[0]->Position.X, firstX + SpaceInvaders::FormationSpeed * 0.5f),
		      "horizontal motion uses formation speed");
		Check(Near(field.Live()[1]->Position.X - field.Live()[0]->Position.X, secondX - firstX),
		      "invaders have no independent horizontal drift");
		Check(Near(field.Live()[0]->Position.Y, firstY), "horizontal motion does not descend");

		SpaceInvaders::FormationConfig edge;
		edge.Rows = 1;
		edge.Columns = 2;
		edge.Start = { SpaceInvaders::FormationRightBound - SpaceInvaders::InvaderSize.X, 100.0f };
		edge.Spacing = { 0.0f, 0.0f };
		field.Populate(edge);
		const float edgeX = field.Live()[0]->Position.X;
		const float edgeY = field.Live()[0]->Position.Y;
		direction = 1.0f;
		Check(SpaceInvaders::AdvanceFormation(field.Live(), 0.1f, direction),
		      "projected boundary crossing produces a drop");
		Check(Near(direction, -1.0f), "boundary crossing reverses direction");
		Check(Near(field.Live()[0]->Position.X, edgeX), "drop frame does not also move horizontally");
		Check(Near(field.Live()[0]->Position.Y, edgeY + SpaceInvaders::FormationDrop),
		      "every invader descends by the fixed drop");
		Check(Near(field.Live()[1]->Position.Y, edgeY + SpaceInvaders::FormationDrop),
		      "formation descends together");

		SpaceInvaders::FormationConfig danger;
		danger.Rows = 1;
		danger.Columns = 1;
		danger.Start = { 200.0f, SpaceInvaders::DangerLineY - SpaceInvaders::InvaderSize.Y };
		field.Populate(danger);
		Check(SpaceInvaders::ReachedDangerLine(field.Live()), "lower invader extent detects danger line");
		field.Live().front()->Position.Y -= 0.1f;
		Check(!SpaceInvaders::ReachedDangerLine(field.Live()), "invader above danger line is safe");
	}

	void TestPoolsAndProjectiles()
	{
		SpaceInvaders::ProjectileField projectiles(2);
		Check(projectiles.TrySpawn({ 10.0f, 100.0f }), "first projectile allocation succeeds");
		Check(projectiles.TrySpawn({ 20.0f, 120.0f }), "second projectile allocation succeeds");
		Check(projectiles.Used() == 2, "projectile pool reports live objects");
		Check(!projectiles.TrySpawn({ 30.0f, 140.0f }), "projectile exhaustion is safely skipped");
		SpaceInvaders::Projectile* first = projectiles.Live().front();
		const Engine::ObjectId firstId = first->Id;
		const float initialY = first->Position.Y;
		projectiles.Update(0.1f);
		Check(Near(first->Position.Y, initialY - SpaceInvaders::ProjectileSpeed * 0.1f),
		      "projectile moves upward at fixed speed");
		const float movedY = first->Position.Y;
		projectiles.Update(0.0f);
		Check(Near(first->Position.Y, movedY), "zero delta does not move projectile");
		Check(projectiles.Destroy(firstId), "destroy removes a pooled projectile");
		Check(projectiles.Used() == 1, "destroy returns a projectile slot");
		Check(projectiles.TrySpawn({ 40.0f, 160.0f }), "freed projectile slot can be reused");
		Check(projectiles.Live().back() == first, "pool reuses the freed projectile address");

		projectiles.Live().front()->Position.Y = -projectiles.Live().front()->Size.Y - 1.0f;
		projectiles.RemoveOffscreen();
		Check(projectiles.Used() == 1, "off-screen projectile releases its slot");
		projectiles.Clear();
		Check(projectiles.Used() == 0, "projectile clear releases all slots");

		SpaceInvaders::InvaderField invaders(4);
		SpaceInvaders::FormationConfig formation;
		formation.Rows = 2;
		formation.Columns = 2;
		invaders.Populate(formation);
		SpaceInvaders::Invader* original = invaders.Live().front();
		Check(invaders.Destroy(original->Id), "destroy removes pooled invader");
		Check(invaders.Used() == 3, "invader destroy returns one slot");
		invaders.Clear();
		Check(invaders.Used() == 0, "invader clear releases all slots");
		invaders.Populate(formation);
		Check(invaders.Used() == 4, "formation rebuild consumes expected slots");
		Check(invaders.Live().back() == original, "formation rebuild reuses returned pool storage");
	}

	void TestPlayerAndInput()
	{
		double now = 0.0;
		SpaceInvaders::Game game([&now] { return now; });
		const float startX = game.Player().GetPosition().X;
		game.RaiseInput(Engine::InputAction::MoveLeft, true);
		game.Update(0.25f);
		Check(game.Player().GetPosition().X < startX, "MoveLeft event moves player left");
		Check(Near(game.Player().GetVelocity().X, -SpaceInvaders::PlayerSpeed),
		      "MoveLeft applies named player speed");
		game.RaiseInput(Engine::InputAction::MoveLeft, false);
		game.RaiseInput(Engine::InputAction::MoveRight, true);
		const float leftX = game.Player().GetPosition().X;
		game.Update(0.25f);
		Check(game.Player().GetPosition().X > leftX, "MoveRight event moves player right");
		const float beforeZero = game.Player().GetPosition().X;
		game.Update(0.0f);
		Check(Near(game.Player().GetPosition().X, beforeZero), "zero delta leaves player still");
		game.Update(10.0f);
		Check(Near(game.Player().GetPosition().X, SpaceInvaders::ScreenWidth - SpaceInvaders::PlayerSize.X),
		      "player clamps at right screen edge");
		game.RaiseInput(Engine::InputAction::MoveRight, false);
		game.RaiseInput(Engine::InputAction::MoveLeft, true);
		game.Update(10.0f);
		Check(Near(game.Player().GetPosition().X, 0.0f), "player clamps at left screen edge");

		game.Reset();
		game.RaiseInput(Engine::InputAction::ActionPrimary, true);
		game.Update(0.0f);
		Check(game.Projectiles().Used() == 1, "ActionPrimary event fires a projectile");
		game.RaiseInput(Engine::InputAction::ActionPrimary, true);
		game.Update(0.0f);
		Check(game.Projectiles().Used() == 1, "fire cooldown rejects immediate second shot");
		now = SpaceInvaders::FireCooldown;
		game.RaiseInput(Engine::InputAction::ActionPrimary, true);
		game.Update(0.0f);
		Check(game.Projectiles().Used() == 2, "fire cooldown allows shot at exact boundary");
		game.RaiseInput(Engine::InputAction::ActionSecondary, true);
		game.Update(0.0f);
		Check(game.Projectiles().Used() == 2, "unused secondary action has no side effect");
	}

	SpaceInvaders::FormationConfig OverlappingFormation(int columns)
	{
		SpaceInvaders::FormationConfig formation;
		formation.Rows = 1;
		formation.Columns = columns;
		formation.Start = { SpaceInvaders::PlayerStart.X + 9.0f, 690.0f };
		formation.Spacing = { 0.0f, 0.0f };
		return formation;
	}

	void TestCollisionWinLoseAndReset()
	{
		double now = 0.0;
		SpaceInvaders::Game game([&now] { return now; }, OverlappingFormation(1));
		game.RaiseInput(Engine::InputAction::ActionPrimary, true);
		game.DispatchEvents();
		Check(game.Projectiles().Used() == 1, "fire dispatch creates projectile before collision phase");
		game.DetectCollisions();
		Check(game.PendingEventCount() == 1, "overlap queues CollisionEvent");
		Check(game.Invaders().Used() == 1, "invader survives until collision dispatch");
		Check(game.Projectiles().Used() == 1, "projectile survives until collision dispatch");
		game.DispatchEvents();
		Check(game.Invaders().Used() == 0, "Collision then Death removes invader through pool");
		Check(game.Projectiles().Used() == 0, "collision handler removes projectile through pool");
		Check(game.Completed(), "destroying last invader sets win state");

		game.RaiseInput(Engine::InputAction::ActionPrimary, true);
		game.DispatchEvents();
		Check(!game.Completed() && !game.GameOver(), "Space action restarts after win");
		Check(game.Invaders().Used() == 1, "win restart repopulates formation");
		Check(game.Projectiles().Used() == 0, "win restart has no stale projectiles");
		Check(Near(game.Player().GetPosition().X, SpaceInvaders::PlayerStart.X), "restart resets player");

		SpaceInvaders::Game doubleTarget([&now] { return now; }, OverlappingFormation(2));
		doubleTarget.RaiseInput(Engine::InputAction::ActionPrimary, true);
		doubleTarget.DispatchEvents();
		doubleTarget.DetectCollisions();
		doubleTarget.DispatchEvents();
		Check(doubleTarget.Invaders().Used() == 1, "one projectile cannot destroy two overlapping invaders");
		Check(!doubleTarget.Completed(), "remaining invader prevents early win");

		SpaceInvaders::FormationConfig miss = OverlappingFormation(1);
		miss.Start.X = 50.0f;
		SpaceInvaders::Game missGame([&now] { return now; }, miss);
		missGame.RaiseInput(Engine::InputAction::ActionPrimary, true);
		missGame.DispatchEvents();
		missGame.DetectCollisions();
		Check(missGame.PendingEventCount() == 0, "AABB miss raises no collision event");
		Check(missGame.Invaders().Used() == 1 && missGame.Projectiles().Used() == 1,
		      "miss leaves projectile and invader alive");

		SpaceInvaders::FormationConfig danger;
		danger.Rows = 1;
		danger.Columns = 1;
		danger.Start = { 200.0f, SpaceInvaders::DangerLineY - SpaceInvaders::InvaderSize.Y };
		SpaceInvaders::Game loseGame([&now] { return now; }, danger);
		loseGame.Update(0.0f);
		Check(loseGame.GameOver(), "invader reaching danger line sets lose state");
		Check(!loseGame.Completed(), "lose state is distinct from completed state");
		loseGame.RaiseInput(Engine::InputAction::ActionPrimary, true);
		loseGame.DispatchEvents();
		Check(!loseGame.GameOver(), "Space action restarts after loss");
		Check(loseGame.Invaders().Used() == 1, "loss restart repopulates formation");

		for (int cycle = 0; cycle < 8; ++cycle)
		{
			loseGame.Reset();
			Check(loseGame.Invaders().Used() == 1, "repeated restart keeps invader pool usage stable");
			Check(loseGame.Projectiles().Used() == 0, "repeated restart clears projectile pool");
		}
	}

	void TestDeterministicSimulation()
	{
		double now = 0.0;
		SpaceInvaders::Game game([&now] { return now; }, OverlappingFormation(3));
		for (int shot = 0; shot < 3; ++shot)
		{
			game.RaiseInput(Engine::InputAction::ActionPrimary, true);
			game.DispatchEvents();
			game.DetectCollisions();
			game.DispatchEvents();
			now += SpaceInvaders::FireCooldown;
		}
		Check(game.Completed(), "headless simulation eliminates entire formation");
		Check(game.Invaders().Used() == 0, "headless win returns every invader slot");
		Check(!game.GameOver(), "headless elimination wins before danger line");

		SpaceInvaders::InvaderField formation;
		formation.Populate({});
		const float initialY = formation.Live().front()->Position.Y;
		float direction = 1.0f;
		int drops = 0;
		for (int step = 0; step < 1000 && drops < 3; ++step)
		{
			if (SpaceInvaders::AdvanceFormation(formation.Live(), 0.1f, direction))
			{
				++drops;
			}
		}
		Check(drops == 3, "headless formation completes multiple boundary reversals");
		Check(Near(formation.Live().front()->Position.Y,
		           initialY + 3.0f * SpaceInvaders::FormationDrop),
		      "multiple reversals produce deterministic downward movement");
	}
}

int main()
{
	TestFormation();
	TestPoolsAndProjectiles();
	TestPlayerAndInput();
	TestCollisionWinLoseAndReset();
	TestDeterministicSimulation();
	std::cout << "Space Invaders tests passed (" << Checks << " checks)\n";
	return 0;
}
