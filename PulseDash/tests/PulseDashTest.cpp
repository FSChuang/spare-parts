#include "ParticleSystem.h"
#include "PlayerController.h"
#include "PulseDashRules.h"

#include "Engine/Event/EventManager.h"
#include "Engine/GameObject/GameObject.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

static int g_Checks = 0;
static int g_Failures = 0;

static void Check(bool condition, const char* name)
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

static bool Near(float actual, float expected, float tolerance = 0.01f)
{
	return std::fabs(actual - expected) <= tolerance;
}

namespace
{
	using namespace PulseDash;

	struct Rig
	{
		Rig()
			: Events([this] { return Now; }),
			  Level(BuildLevel()),
			  Player(1, Engine::ObjectType::Player, StartPosition, { PlayerSize, PlayerSize }),
			  Controller(Events, Player, Level)
		{
			Player.SetVelocity({ 0.0f, 0.0f });
			Controller.RequestSpawn();
			Events.DispatchDue();
		}

		void Advance(float deltaTime)
		{
			Now += deltaTime;
			Controller.BeginFrame();
			Events.DispatchDue();
			if (Controller.State().Alive && !Controller.State().Completed)
			{
				Controller.Simulate(deltaTime);
				Controller.DetectCollisions();
				Events.DispatchDue();
			}
		}

		void SettleOnGround()
		{
			Advance(0.0f);
		}

		void Jump()
		{
			Controller.RaiseJumpInput();
			Events.DispatchDue();
		}

		double Now = 0.0;
		Engine::EventManager Events;
		std::vector<LevelObject> Level;
		Engine::GameObject Player;
		PlayerController Controller;
	};

	const LevelObject& FirstOfType(const std::vector<LevelObject>& level, LevelObjectType type)
	{
		return *std::find_if(level.begin(), level.end(),
		                     [type](const LevelObject& object) { return object.Type == type; });
	}

	const LevelObject& BlockAt(const std::vector<LevelObject>& level, float x)
	{
		return *std::find_if(level.begin(), level.end(),
		                     [x](const LevelObject& object)
		                     {
			                     return object.Type == LevelObjectType::Block && Near(object.Position.X, x);
		                     });
	}
}

int main()
{
	using namespace PulseDash;

	// The handcrafted level has all four recognizable sections and a safe ordered finish.
	{
		const std::vector<LevelObject> level = BuildLevel();
		auto countType = [&](LevelObjectType type)
		{
			return std::count_if(level.begin(), level.end(),
			                     [type](const LevelObject& object) { return object.Type == type; });
		};
		Check(countType(LevelObjectType::Block) >= 16, "Level_HasGroundAndPlatformBlocks");
		Check(countType(LevelObjectType::Spike) >= 18, "Level_HasMultipleSpikePatterns");
		Check(countType(LevelObjectType::JumpPad) == 1, "Level_HasOneClearJumpPad");
		Check(countType(LevelObjectType::Finish) == 1, "Level_HasExactlyOneFinish");
		Check(countType(LevelObjectType::DeathZone) == 1, "Level_HasFallDeathZone");

		bool intro = false;
		bool rhythm = false;
		bool padSection = false;
		bool finalChallenge = false;
		float latestHazardX = 0.0f;
		bool spawnSafe = true;
		for (const LevelObject& object : level)
		{
			if (object.Type == LevelObjectType::Spike)
			{
				intro = intro || object.Position.X < 3800.0f;
				rhythm = rhythm || (object.Position.X >= 3800.0f && object.Position.X < 8000.0f);
				finalChallenge = finalChallenge || object.Position.X >= 12000.0f;
				latestHazardX = std::max(latestHazardX, object.Position.X);
				spawnSafe = spawnSafe && !RectsOverlap(StartPosition, { PlayerSize, PlayerSize },
				                                      SpikeHitboxPosition(object), SpikeHitboxSize(object));
			}
			padSection = padSection || (object.Type == LevelObjectType::JumpPad && object.Position.X >= 8000.0f &&
			                             object.Position.X < 12000.0f);
		}
		Check(intro && rhythm && padSection && finalChallenge, "Level_ContainsAllFourDesignedSections");
		Check(spawnSafe, "Level_SpawnDoesNotOverlapHazard");
		Check(latestHazardX < FinishX, "Level_FinishFollowsEveryRequiredHazard");
		const float clearSeconds = (FinishX - StartPosition.X) / RunSpeed;
		Check(clearSeconds >= 45.0f && clearSeconds <= 75.0f, "Level_TargetClearTimeIsWithinRequestedRange");
	}

	// Progress and camera are pure, clamped rules.
	{
		Check(Near(ProgressForPlayer(StartPosition.X), 0.0f), "Progress_IsZeroAtStart");
		Check(Near(ProgressForPlayer((StartPosition.X + FinishX) * 0.5f), 0.5f), "Progress_IsHalfAtMidpoint");
		Check(Near(ProgressForPlayer(FinishX), 1.0f), "Progress_IsOneAtFinish");
		Check(ProgressForPlayer(-1000.0f) == 0.0f && ProgressForPlayer(FinishX + 1000.0f) == 1.0f,
		      "Progress_ClampsOutsideLevel");

		HorizontalCamera camera;
		camera.Update(CameraAnchorX - 50.0f);
		Check(camera.X() == 0.0f, "Camera_DoesNotScrollBeforeThreshold");
		camera.Update(1000.0f);
		Check(Near(camera.X(), 1000.0f - CameraAnchorX), "Camera_FollowsAfterThreshold");
		camera.Reset();
		Check(camera.X() == 0.0f, "Camera_ResetReturnsToLevelOrigin");
	}

	// Spawn, ground stability, automatic motion, and zero-delta behavior.
	{
		Rig rig;
		Check(rig.Controller.State().Alive && rig.Controller.State().Attempts == 1,
		      "Spawn_InitialEventBeginsFirstAttempt");
		Check(Near(rig.Player.GetPosition().X, StartPosition.X) && Near(rig.Player.GetPosition().Y, StartPosition.Y),
		      "Spawn_ResetsPlayerPosition");
		rig.SettleOnGround();
		Check(rig.Controller.State().Grounded, "GroundLanding_MakesPlayerGrounded");
		const float beforeZero = rig.Player.GetPosition().X;
		rig.Advance(0.0f);
		Check(Near(rig.Player.GetPosition().X, beforeZero), "Player_ZeroDeltaDoesNotMove");
		Check(rig.Controller.State().Grounded, "GroundedState_RemainsStableAcrossZeroDelta");
		rig.Advance(0.1f);
		Check(Near(rig.Player.GetVelocity().X, RunSpeed), "Player_AutoRunVelocityIsConstant");
		Check(Near(rig.Player.GetPosition().X, beforeZero + RunSpeed * 0.1f), "Player_AutoRunAdvancesWorldPosition");
		for (int frame = 0; frame < 3; ++frame)
		{
			rig.Advance(0.016f);
		}
		Check(rig.Controller.State().Grounded, "GroundedState_DoesNotFlickerAcrossFrames");
	}

	// Jump is event-driven, grounded-only, affected by gravity, and rotates only in the air.
	{
		Rig rig;
		rig.SettleOnGround();
		rig.Jump();
		Check(Near(rig.Player.GetVelocity().Y, JumpVelocity), "InputEvent_GroundedJumpAppliesImpulse");
		Check(!rig.Controller.State().Grounded, "InputEvent_JumpClearsGroundedState");
		const float jumpVelocity = rig.Player.GetVelocity().Y;
		rig.Jump();
		Check(Near(rig.Player.GetVelocity().Y, jumpVelocity), "InputEvent_MidAirJumpIsIgnored");
		const float rotationBefore = rig.Controller.State().RotationRadians;
		rig.Advance(0.1f);
		Check(rig.Player.GetVelocity().Y > JumpVelocity, "Physics_GravityChangesVerticalVelocity");
		Check(rig.Controller.State().RotationRadians > rotationBefore, "Player_AirborneRotationAdvances");

		for (int frame = 0; frame < 100 && !rig.Controller.State().Grounded; ++frame)
		{
			rig.Advance(0.016f);
		}
		constexpr float QuarterTurn = 1.57079632679489661923f;
		const float quarterTurns = rig.Controller.State().RotationRadians / QuarterTurn;
		Check(rig.Controller.State().Grounded, "Player_JumpEventuallyLands");
		Check(Near(quarterTurns, std::round(quarterTurns), 0.001f), "Player_LandingSnapsRotationToQuarterTurn");
	}

	// Elevated block landing is resolved from above; contact from below is never a landing.
	{
		Rig rig;
		const LevelObject& block = BlockAt(rig.Level, 2200.0f);
		rig.Player.SetPosition({ block.Position.X + 10.0f, block.Position.Y - PlayerSize - 8.0f });
		rig.Player.SetVelocity({ RunSpeed, 100.0f });
		rig.Controller.BeginFrame();
		rig.Controller.Simulate(0.06f);
		rig.Controller.DetectCollisions();
		rig.Events.DispatchDue();
		Check(rig.Controller.State().Grounded, "BlockLanding_FromAboveIsGrounded");
		Check(Near(rig.Player.GetPosition().Y, block.Position.Y - PlayerSize), "BlockLanding_SnapsToBlockTop");
	}
	{
		Rig rig;
		const LevelObject& block = BlockAt(rig.Level, 2200.0f);
		rig.Player.SetPosition({ block.Position.X + 10.0f, block.Position.Y + 10.0f });
		rig.Player.SetVelocity({ RunSpeed, -100.0f });
		rig.Controller.BeginFrame();
		rig.Controller.Simulate(0.0f);
		rig.Controller.DetectCollisions();
		rig.Events.DispatchDue();
		Check(!rig.Controller.State().Grounded, "BlockContact_FromBelowIsNotFalseLanding");
		Check(!rig.Controller.State().Alive, "BlockSideOrBelowContactIsLethal");
	}

	// Spike collision uses an inset hitbox and enters the queued Collision -> Death -> Spawn path.
	{
		Rig rig;
		const LevelObject& spike = FirstOfType(rig.Level, LevelObjectType::Spike);
		rig.Player.SetPosition({ spike.Position.X - PlayerSize + 4.0f, StartPosition.Y });
		rig.Player.SetVelocity({ RunSpeed, 0.0f });
		rig.Controller.BeginFrame();
		rig.Controller.Simulate(0.0f);
		rig.Controller.DetectCollisions();
		rig.Events.DispatchDue();
		Check(RectsOverlap(rig.Player.GetPosition(), rig.Player.GetSize(), spike.Position, spike.Size),
		      "Spike_VisualBoundsCanOverlapAtForgivingMargin");
		Check(rig.Controller.State().Alive, "Spike_ForgivingMarginIsNotLethal");
	}
	{
		Rig rig;
		const LevelObject& spike = FirstOfType(rig.Level, LevelObjectType::Spike);
		int deathEvents = 0;
		Engine::ScopedSubscription deathCounter(
		    rig.Events, Engine::EventType::Death,
		    [&deathEvents](const Engine::Event&) { ++deathEvents; });
		rig.Player.SetPosition({ spike.Position.X + 8.0f, StartPosition.Y });
		rig.Player.SetVelocity({ RunSpeed, 0.0f });
		rig.Controller.BeginFrame();
		rig.Controller.Simulate(0.0f);
		rig.Controller.DetectCollisions();
		Check(deathEvents == 0 && rig.Controller.State().Alive && rig.Events.PendingCount() > 0,
		      "Spike_DetectionQueuesCollisionWithoutDirectDeath");
		rig.Events.DispatchDue();
		Check(deathEvents == 1 && !rig.Controller.State().Alive, "Spike_CollisionRaisesOneDeathEvent");
		Check(rig.Events.PendingCount() == 1, "DeathEvent_SchedulesOneDelayedSpawn");

		rig.Now = RestartDelay - 0.01;
		rig.Events.DispatchDue();
		Check(!rig.Controller.State().Alive, "Spawn_DoesNotRunBeforeRestartDelay");
		rig.Now = RestartDelay + 0.01;
		rig.Events.DispatchDue();
		Check(rig.Controller.State().Alive && rig.Controller.State().Attempts == 2,
		      "Spawn_RestartsAfterConfiguredDelay");
		Check(Near(rig.Player.GetPosition().X, StartPosition.X), "Spawn_RestartReturnsToLevelStart");
	}
	{
		Rig rig;
		int deathEvents = 0;
		Engine::ScopedSubscription deathCounter(
		    rig.Events, Engine::EventType::Death,
		    [&deathEvents](const Engine::Event&) { ++deathEvents; });
		rig.Player.SetPosition({ 1504.0f, StartPosition.Y });
		rig.Player.SetVelocity({ RunSpeed, 0.0f });
		rig.Controller.BeginFrame();
		rig.Controller.Simulate(0.0f);
		rig.Controller.DetectCollisions();
		rig.Events.DispatchDue();
		Check(deathEvents == 1, "DeathGuard_MultipleSpikeContactsRaiseOneDeath");
	}

	// Jump pad contact launches without input and is stronger than the normal jump.
	{
		Rig rig;
		const LevelObject& pad = FirstOfType(rig.Level, LevelObjectType::JumpPad);
		rig.Player.SetPosition({ pad.Position.X + 10.0f, StartPosition.Y });
		rig.Player.SetVelocity({ RunSpeed, 0.0f });
		rig.Controller.BeginFrame();
		rig.Controller.Simulate(0.0f);
		rig.Controller.DetectCollisions();
		rig.Events.DispatchDue();
		Check(Near(rig.Player.GetVelocity().Y, JumpPadVelocity), "JumpPad_ContactAutomaticallyLaunchesPlayer");
		Check(std::fabs(JumpPadVelocity) > std::fabs(JumpVelocity), "JumpPad_ImpulseIsStrongerThanNormalJump");
		Check(!rig.Controller.State().Grounded, "JumpPad_LaunchLeavesPlayerAirborne");
	}

	// Finish is explicit, stops motion, and makes later hazards inert.
	{
		Rig rig;
		const LevelObject& finish = FirstOfType(rig.Level, LevelObjectType::Finish);
		rig.Player.SetPosition({ finish.Position.X, StartPosition.Y });
		rig.Player.SetVelocity({ RunSpeed, 0.0f });
		rig.Controller.BeginFrame();
		rig.Controller.Simulate(0.0f);
		rig.Controller.DetectCollisions();
		rig.Events.DispatchDue();
		Check(rig.Controller.State().Completed, "Finish_EnteringPortalCompletesLevel");
		Check(Near(rig.Player.GetVelocity().X, 0.0f) && Near(rig.Player.GetVelocity().Y, 0.0f),
		      "Finish_CompletedPlayerStopsMoving");

		const LevelObject& spike = FirstOfType(rig.Level, LevelObjectType::Spike);
		rig.Player.SetPosition({ spike.Position.X + 8.0f, StartPosition.Y });
		rig.Controller.DetectCollisions();
		rig.Events.DispatchDue();
		Check(rig.Controller.State().Alive && rig.Controller.State().Completed,
		      "Finish_CompletedPlayerNoLongerDiesToHazards");
	}

	// A simple obstacle-aware runner can traverse the complete handcrafted level without a restart.
	// This is a reachability check, not a claim about final human difficulty or timing.
	{
		Rig rig;
		rig.SettleOnGround();
		constexpr float FixedStep = 1.0f / 120.0f;
		constexpr int MaximumFrames = 75 * 120;
		auto dangerAhead = [&rig]
		{
			const float playerX = rig.Player.GetPosition().X;
			for (const LevelObject& object : rig.Level)
			{
				const bool raisedBlock = object.Type == LevelObjectType::Block && object.Position.Y < GroundY;
				const float triggerDistance = raisedBlock ? 210.0f : 70.0f;
				if ((object.Type == LevelObjectType::Spike || raisedBlock) &&
				    object.Position.X - playerX > 0.0f && object.Position.X - playerX < triggerDistance)
				{
					return true;
				}
			}

			for (const LevelObject& surface : rig.Level)
			{
				const bool standingOnSurface = surface.Type == LevelObjectType::Block &&
				    Near(rig.Player.GetPosition().Y + PlayerSize, surface.Position.Y, 0.1f) &&
				    playerX + PlayerSize > surface.Position.X && playerX < surface.Position.X + surface.Size.X;
				if (!standingOnSurface)
				{
					continue;
				}

				const float surfaceEnd = surface.Position.X + surface.Size.X;
				bool continues = false;
				for (const LevelObject& next : rig.Level)
				{
					continues = continues || (next.Type == LevelObjectType::Block &&
					    Near(next.Position.Y, surface.Position.Y) && next.Position.X <= surfaceEnd + 1.0f &&
					    next.Position.X + next.Size.X > surfaceEnd);
				}
				const float edgeTrigger = surface.Position.Y < GroundY ? 0.0f : 90.0f;
				if (!continues && surfaceEnd - playerX > 0.0f && surfaceEnd - playerX < edgeTrigger)
				{
					return true;
				}
			}
			return false;
		};
		for (int frame = 0; frame < MaximumFrames && !rig.Controller.State().Completed; ++frame)
		{
			const bool onElevatedBlock = rig.Player.GetPosition().Y < StartPosition.Y - 0.1f;
			if (rig.Controller.State().Grounded && (onElevatedBlock || dangerAhead()))
			{
				rig.Jump();
			}
			rig.Advance(FixedStep);
		}
		Check(rig.Controller.State().Completed, "Level_CompleteCourseIsReachableBySimulation");
		Check(rig.Controller.State().Attempts == 1, "Level_ReachabilityRunNeedsNoRestart");
	}

	// Pool-backed particles reuse storage, expire cleanly, and drop cosmetics at capacity.
	{
		ParticleSystem particles(4);
		Check(particles.Capacity() == 4 && particles.Used() == 0, "Particles_UsesConfiguredPoolCapacity");
		particles.BeginTrail(0.0);
		particles.EmitTrail({ 100.0f, 100.0f }, 0.0);
		Check(particles.Used() == 1, "Particles_TrailAllocatesFromPool");
		Particle* firstAddress = particles.LiveParticles().front();
		particles.EmitTrail({ 100.0f, 100.0f }, TrailInterval * 0.5);
		Check(particles.Used() == 1, "Particles_TrailUsesLogicalIntervalNotFrameCount");
		particles.Update(1.0f);
		Check(particles.Used() == 0 && particles.LiveParticles().empty(), "Particles_ExpiredTrailReturnsSlotToPool");
		particles.BeginTrail(2.0);
		particles.EmitTrail({ 100.0f, 100.0f }, 2.0);
		Check(particles.LiveParticles().front() == firstAddress, "Particles_FreedPoolAddressIsReused");
		particles.Clear();

		const std::size_t burstCreated = particles.SpawnDeathBurst({ 100.0f, 100.0f }, 10);
		Check(burstCreated == 4 && particles.Used() == 4, "Particles_DeathBurstRespectsPoolCapacity");
		Check(particles.LiveParticles().size() == particles.Capacity(), "Particles_ExhaustionDropsExtrasWithoutCrash");
		particles.Update(1.0f);
		Check(particles.Used() == 0, "Particles_DeathBurstEventuallyReturnsEverySlot");
	}

	std::printf("\n%d checks: %s\n", g_Checks, g_Failures == 0 ? "all passed." : "some FAILED.");
	return g_Failures == 0 ? 0 : 1;
}
