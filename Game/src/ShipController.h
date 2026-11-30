#pragma once

#include "Engine/Core/Core.h"
#include "Engine/Event/EventManager.h"
#include "Engine/GameObject/GameObject.h"
#include "Engine/GameObject/GameObjectRegistry.h"

#include "ArenaRules.h"
#include "BulletField.h"

#include <functional>
#include <limits>

// The LOCAL ship's gameplay, driven by the Engine event system.
// Spare Parts-specific and deliberately SDL-free and network-free, so the whole event flow is
// unit tested without a Game. It is built around ScopedSubscriptions, a per-frame death guard and a real
// Input -> Collision -> Death -> Spawn chain.
//
// The ship's generic physical state (position, size, velocity, network id, colour) lives in an
// Engine::GameObject. Everything ship-specific (heading, alive, fire cooldown, boost, invulnerability)
// lives in ShipState here — never in the Engine.
//
// Game remains responsible for the scene, the bullet field, world update order, networking and
// rendering. This class never owns any of those; it only acts on the ship object and fires
// into / consumes bullets from the BulletField it is handed.
//
// THE EVENT CHAIN
//   Input       MoveLeft / MoveRight (held) set rotation intent; ActionPrimary fires;
//               ActionSecondary starts a boost when it is ready.
//   Collision   Raised by DetectBulletHits() when a bullet overlaps the ship, and by
//               DetectSolidHits() when the ship touches a wall or obstacle. Detection never kills
//               anything. The handler is what makes either lethal: a bullet is consumed, and unless
//               the ship is invulnerable it raises Death. (There is no wrap-around: the walls are
//               solid and deadly.)
//   Death       The handler marks the ship dead, stops it, and SCHEDULES a Spawn
//               `RespawnDelay` later. It does not revive anything.
//   Spawn       The ONE place a ship becomes alive: position, heading (toward the arena
//               centre), velocity, alive, and the start of the invulnerability window. The
//               initial spawn at start-up goes through here too (a ship starts dead).
// Spawn.Position is the ship's CENTRE in arena coordinates.
//
// TIME. Cooldowns, boost, respawn and invulnerability use the logical clock handed in (the same
// Timeline-backed source as the EventManager), so pausing or scaling the Timeline stretches
// them exactly as it stretches movement. Movement uses the Timeline-scaled deltaTime.

/// Ship-specific gameplay state (see the file comment).
struct ShipState
{
	float HeadingRadians = 0.0f;
	bool Alive = false;
	/// Logical time of the last shot; -infinity until the first, so the first shot is never
	/// blocked by the cooldown.
	double LastFireTime = -std::numeric_limits<double>::infinity();
	/// Logical time until which the ship cannot be killed.
	double InvulnerableUntil = -std::numeric_limits<double>::infinity();
	/// Logical times controlling the active boost window and the next allowed boost.
	double BoostUntil = -std::numeric_limits<double>::infinity();
	double BoostReadyAt = -std::numeric_limits<double>::infinity();
};

/// Everything about the live ship that replay playback overwrites, captured so it can be put back.
/// Timers are stored as REMAINING durations, not absolute times: playback consumes logical
/// time, so absolute timestamps would have expired by the time it ends.
struct ShipSnapshot
{
	Engine::Vector2 Position;      // the ship object's position (top-left, like every GameObject)
	Engine::Vector2 Velocity;
	float HeadingRadians;
	bool Alive;
	double CooldownRemaining;      // seconds until the next shot is allowed; 0 = ready
	double InvulnerabilityRemaining; // seconds of protection left; 0 = none
	double BoostRemaining;         // seconds left at boosted speed; 0 = normal speed
	double BoostCooldownRemaining; // seconds until another boost may begin; 0 = ready
};

struct ShipConfig
{
	float Speed;               // px/s, forward
	float BoostSpeed;          // px/s while boost is active
	float RotationSpeed;       // rad/s
	float Radius;              // collision circle
	float MuzzleDistance;      // bullet spawn distance ahead of the centre
	double FireCooldown;       // s
	double RespawnDelay;       // s
	double InvulnerabilityDuration; // s
	double BoostDuration;      // s at BoostSpeed
	double BoostCooldown;      // s between boost starts
};

// Dispatch priorities for events due at the same logical time (a tie-breaker only: the
// EventManager orders by timestamp first). Input applies first; a Spawn takes effect before
// anything else queued beside it.
constexpr Engine::EventPriority InputEventPriority = Engine::EventPriority::High;
constexpr Engine::EventPriority CollisionEventPriority = Engine::EventPriority::Normal;
constexpr Engine::EventPriority DeathEventPriority = Engine::EventPriority::High;
constexpr Engine::EventPriority SpawnEventPriority = Engine::EventPriority::Critical;

class ShipController
{
public:
	/// Told about every bullet this ship actually fires: its starting centre and heading.
	using ShotListener = std::function<void(Engine::Vector2 origin, float headingRadians)>;

	/// `events`, `objects` and `bullets` must outlive this controller (Game declares them
	/// first). `selectSpawnCentre` is asked for the ship's spawn point each time it dies.
	/// `timeSource` is the logical clock. Subscribes the handlers; removed on destruction.
	ShipController(Engine::EventManager& events, Engine::GameObjectRegistry& objects, BulletField& bullets,
	               Engine::ObjectId shipId, ShipConfig config, std::function<Engine::Vector2()> selectSpawnCentre,
	               std::function<double()> timeSource);

	// Handlers capture `this`, so the controller must never be copied or moved.
	ShipController(const ShipController&) = delete;
	ShipController& operator=(const ShipController&) = delete;

	/// Start of a frame: allows a new death to be raised (see RaiseDeath).
	void BeginFrame();

	/// Turns this frame's held rotate keys, fresh fire press, and chord edge into Input events. A
	/// MoveLeft/MoveRight event is raised only when that held key CHANGED since the last
	/// call; ActionPrimary and ActionSecondary are raised once per supplied edge.
	void RaiseInputEvents(bool leftHeld, bool rightHeld, bool firePressed, bool boostPressed);

	/// Turns the ship by the current rotation intent and sets its forward velocity; a dead
	/// ship gets zero velocity instead. Every frame; a zero `deltaTime` leaves the heading
	/// unchanged. The caller integrates the velocity with the physics system afterwards.
	void ApplySteering(float deltaTime);

	/// Raises a Collision{ship, solid} event for every wall or obstacle (registry object of type
	/// Boundary) the ship's circle currently overlaps. Does nothing while dead or invulnerable
	/// (a solid is not consumed, so there is nothing to observe), and changes no state itself.
	void DetectSolidHits();

	/// Raises a Collision{ship, bullet} event for every bullet, not fired by this ship,
	/// currently overlapping it. Does nothing while dead. Changes no state itself.
	void DetectBulletHits();

	/// Registers the one listener told of each bullet this ship successfully fires (Game wires
	/// it to the network announcement). It is NOT called for a shot that is blocked by the
	/// cooldown or by the ship being dead — only when a bullet really came into existence.
	void SetShotListener(ShotListener listener);

	/// Raises a Spawn event placing the ship's centre at `centre` (the initial spawn).
	void RequestSpawn(Engine::Vector2 centre);

	/// Replay playback gate. While on, this controller does not drive the live ship: Input,
	/// Collision, Death and Spawn events are ignored (a replayed event is OBSERVED, the recorded
	/// sample owns what is shown — in particular a replayed Death schedules no real Spawn and a
	/// replayed ActionPrimary fires nothing), and RaiseInputEvents, ApplySteering,
	/// DetectSolidHits and DetectBulletHits do nothing. Turning it off resumes normal gameplay.
	void SetPlaybackMode(bool playback);
	bool IsPlaybackMode() const;

	/// Reads the state playback will overwrite (see ShipSnapshot).
	ShipSnapshot Capture() const;
	/// Puts a captured snapshot back. The timers are rebased onto the CURRENT logical time: a
	/// cooldown with 0.2 s left has 0.2 s left again from now; a finished one stays finished.
	void Restore(const ShipSnapshot& snapshot);
	/// Replay only: shows the recorded ship (centre, velocity, heading, alive flag).
	void ApplyReplayPose(Engine::Vector2 centre, Engine::Vector2 velocity, float headingRadians, bool alive);

	const ShipState& State() const;
	bool IsAlive() const;
	bool IsInvulnerable() const;
	bool IsBoosting() const;
	float Heading() const;

private:
	void OnInput(const Engine::InputEventData& input);
	void OnCollision(const Engine::CollisionEventData& collision);
	void OnDeath(const Engine::DeathEventData& death);
	void OnSpawn(const Engine::SpawnEventData& spawn);

	void TryFire();
	void TryBoost();
	void ResetBoost();
	void RaiseDeath(Engine::ObjectId cause);
	Engine::GameObject& Ship();

	Engine::EventManager& m_Events;
	Engine::GameObjectRegistry& m_Objects;
	BulletField& m_Bullets;
	Engine::ObjectId m_ShipId;
	ShipConfig m_Config;
	std::function<Engine::Vector2()> m_SelectSpawnCentre;
	std::function<double()> m_TimeSource;
	ShotListener m_ShotListener;

	// What the keys looked like at the last RaiseInputEvents() call (observation), kept
	// separate from the intent the Input handler maintains (state).
	bool m_LeftHeldLastFrame = false;
	bool m_RightHeldLastFrame = false;

	bool m_RotateLeft = false;
	bool m_RotateRight = false;
	bool m_DeathRaisedThisFrame = false;
	bool m_PlaybackMode = false;
	ShipState m_State;

	// Declared last: destroyed first, unsubscribing while the EventManager is still alive.
	Engine::ScopedSubscription m_InputSubscription;
	Engine::ScopedSubscription m_CollisionSubscription;
	Engine::ScopedSubscription m_DeathSubscription;
	Engine::ScopedSubscription m_SpawnSubscription;
};
