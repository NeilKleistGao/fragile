#ifndef __FRAGILE_TOP_DOWN_MOVEMENT_COMPONENT_H__
#define __FRAGILE_TOP_DOWN_MOVEMENT_COMPONENT_H__

#include "../framework/info.h"
#include "fragile/framework/physics/aabb.h"

#include <cstdint>
#include <variant>

namespace fragile::framework {
class FPawn;
}
namespace fragile::top_down {

using FInfo = framework::FInfo;

/**
 * @brief Moves its parent pawn by the movement input accumulated on it.
 *
 * Every physics frame the component drains FPawn::consume_movement() and
 * steers a velocity per axis: held input accelerates the pawn
 * (acceleration), an idle axis decelerates (friction), and the speed is
 * capped at max_speed. Before each step the pawn's FAABB sensor points are
 * probed at the predicted position against the level's collidable tiles and
 * actors (FPhysicsWorld::hit_all with the pawn's collision_mask). At a contact
 * the component removes velocity into the surface and continues the remaining
 * displacement along the collision tangent for up to the configured number of
 * iterations. Collision and area-overlap signals are delegated to FCollider.
 * Parent it under an FPawn to make the movement input gathered by a controller
 * - typically FTopDownController - take effect; it works with any source of
 * movement input.
 */
class FTopDownMovementComponent : public FInfo {
	GDCLASS(FTopDownMovementComponent, FInfo)

private:
	/** @brief Outcome of an empty step: no distance was requested (see move_and_collide()). */
	struct NoOp {};

	/** @brief Outcome of a step whose requested motion was consumed or slid to completion. */
	struct Moved {
		/** @brief Distance actually traveled while resolving the step, in pixels. */
		float moved;
	};

	/**
	 * @brief Outcome of a blocked step: a collision cut the move short.
	 *
	 * Besides the distance really moved it carries the sideways clearance of
	 * the obstacle's corner: the slide along the perpendicular axis that
	 * would have let the pawn pass. 0 when more than one sensor point was hit.
	 */
	struct Blocked {
		/** @brief Distance actually moved after the pixel rollback, in pixels. */
		float moved;
		/** @brief Sideways slide, in pixels, that would clear the obstacle's corner. */
		float corner_correctness;
	};

	/** @brief Outcome of one movement step: NoOp, Moved or Blocked. */
	using collision_result = std::variant<NoOp, Moved, Blocked>;

	/** @brief Movement speed in pixels per second at full input strength. */
	float max_speed{ 100.0f };

	/** @brief Acceleration in pixels per second squared while an axis receives input. */
	float acceleration{ 50.0f };

	/**
	 * @brief Deceleration in pixels per second squared on an idle axis.
	 *
	 * Applied by apply_friction() in the direction opposite to the axis'
	 * velocity, clamped so friction never reverses the velocity's sign.
	 */
	float friction{ 100.0f };

	/**
	 * @brief Deceleration in pixels per second squared applied to @c launch_velocity.
	 *
	 * Decays external impulse velocity smoothly toward zero along its direction
	 * without capping it to @c max_speed.
	 */
	float launch_friction{ 500.0f };

	/**
	 * @brief Fraction of movement input honored while a launch impulse is active.
	 *
	 * Clamped to [0, 1]. 0 blocks controller steering until @c launch_velocity
	 * decays to zero (preventing high locomotion acceleration from cancelling
	 * knockback); 1 keeps full steering input during a launch.
	 */
	float launch_control_factor{ 0.0f };

	/**
	 * @brief Whether a blocked step may slide the pawn around terrain corners.
	 *
	 * Assigned through the @c enable_corner_correctness property. When set,
	 * a step blocked solely by a single static FTileCollider corner is followed
	 * by the sideways correction carried by the Blocked result - but only while
	 * no movement input is held on the other axis (see the physics step in
	 * _notification). Dynamic actor colliders (FAABB) do not trigger corner
	 * correction.
	 */
	bool enable_corner_correctness{ false };

	/** @brief Active locomotion velocity in pixels per second, clamped to max_speed. */
	Vector2 velocity{};

	/**
	 * @brief External impulse velocity (e.g. knockback) in pixels per second.
	 *
	 * Kept separate from @c velocity so impulses are not clamped by @c max_speed
	 * and decay independently through @c launch_friction.
	 */
	Vector2 launch_velocity{};

	/**
	 * @brief Speed actually applied during the latest physics frame, in px/s.
	 *
	 * Computed by the physics step from the distance the axis steps really
	 * moved (a step cancelled by collision contributes 0) divided by the frame
	 * delta, and reported by get_current_speed().
	 */
	float current_speed{ 0.0f };

	framework::physics::FAABB* aabb{ nullptr };

	NodePath aabb_path{};

	/**
	 * @brief Instance ID of the FController whose direction lock is currently owned by a launch.
	 *
	 * 0 when this component does not own a lock (including when another system
	 * already had the controller's direction locked before the launch started).
	 */
	uint64_t locked_controller_id{ 0 };

	/**
	 * @brief Decays @c launch_velocity toward zero along its current direction.
	 *
	 * @param delta Physics-frame delta in seconds.
	 */
	void decay_launch_velocity(float delta);

	/** @brief Locks the possessing controller's facing direction while a launch is active. */
	void acquire_launch_direction_lock();

	/** @brief Restores the controller's facing direction lock owned by this component, if any. */
	void release_launch_direction_lock();

	/**
	 * @brief Advances the pawn along @p axis and applies the input acceleration.
	 *
	 * Steps by the axis' share of velocity (the previous frame's motion),
	 * then speeds the velocity up by @c movement * acceleration * delta; a
	 * fully blocked step skips that frame's acceleration. Contacts remove
	 * velocity into their surfaces and may slide the remaining step along
	 * their tangents. When the step is blocked and
	 * @p should_correct_at_corners is set, the pawn is additionally slid
	 * sideways around the obstacle's corner. The frame's clamp to @c max_speed
	 * runs at the end of the physics step.
	 *
	 * @param pawn Pawn to move.
	 * @param axis Unit axis to move along (X or Y).
	 * @param movement Movement input strength on @p axis.
	 * @param delta Physics-frame delta in seconds.
	 * @param should_correct_at_corners Whether a blocked step slides the pawn
	 *        around the obstacle's corner.
	 * @return The distance actually moved along @p axis in pixels: 0 when the
	 *         step was empty, and less than requested when a collision cut it
	 *         short.
	 */
	float move_along(framework::FPawn& pawn, const Vector2& axis, float movement, float delta, bool should_correct_at_corners);

	/**
	 * @brief Advances the pawn along @p axis and brakes its velocity on it.
	 *
	 * Steps by the axis' share of velocity, then decelerates by
	 * @c friction * delta, stopping at zero velocity instead of reversing.
	 * Used on an axis whose movement input went idle. When the step is
	 * blocked and @p should_correct_at_corners is set, the pawn is
	 * additionally slid sideways around the obstacle's corner.
	 *
	 * @param pawn Pawn to move.
	 * @param axis Unit axis to move along, pointing against the velocity.
	 * @param delta Physics-frame delta in seconds.
	 * @param should_correct_at_corners Whether a blocked step slides the pawn
	 *        around the obstacle's corner.
	 * @return The distance actually moved along @p axis in pixels: 0 when the
	 *         step was empty, and less than requested when a collision cut it
	 *         short.
	 */
	float apply_friction(framework::FPawn& pawn, const Vector2& axis, float delta, bool should_correct_at_corners);

	/**
	 * @brief Steps the pawn by @p distance, sliding along contacts unless motion is blocked.
	 *
	 * Sweeps the pawn's FAABB sensor points from their current position to
	 * the predicted one and collects every hit with the pawn's collision_mask.
	 * Only contacts at the earliest hit time participate in the response. The
	 * step moves to the last whole-pixel position before that contact, then the
	 * unconsumed displacement and velocity are projected onto the contact
	 * tangents. The next iteration sweeps the projected remainder from the new
	 * position, so sliding into another obstacle cannot tunnel through it.
	 * Contacts whose outward normals do not oppose the motion are ignored;
	 * this lets tangential and outward motion leave a surface instead of
	 * repeatedly colliding at zero progress. Up to
	 * @c get_collision_iterations() rounds are available for one step.
	 *
	 * @param pawn Pawn to move.
	 * @param axis Unit axis the step is taken along.
	 * @param distance Offset to step by, in pixels.
	 * @return NoOp for an empty step; Moved when all remaining motion was
	 *         consumed, including after sliding; Blocked when no tangential
	 *         motion remains or the iteration limit was reached. Its moved
	 *         distance includes every completed partial move, and its
	 *         corner_correctness describes the most recent blocking contact.
	 */
	collision_result move_and_collide(framework::FPawn& pawn, const Vector2& axis, const Vector2& distance);

protected:
	static void _bind_methods();

public:
	/**
	 * @brief Declares the extension's top-down project settings.
	 *
	 * Registers the "fragile/top down/collision iterations" entry in
	 * ProjectSettings (default 4) so the collision-resolution rounds are
	 * configured per project instead of per movement component. Called once by
	 * initialize_fragile_module().
	 */
	static void register_project_settings();

	/**
	 * @brief Returns the maximum number of collision-resolution rounds per movement step.
	 *
	 * Reads the "fragile/top down/collision iterations" project setting,
	 * clamped to at least 1. Falls back to 4 when the setting is missing.
	 *
	 * @return The collision-resolution rounds available to one movement step.
	 */
	[[nodiscard]] static int get_collision_iterations();

	/** @brief Sets the movement speed in pixels per second. */
	void set_max_speed(float v) { max_speed = v; }
	/** @brief Returns the movement speed in pixels per second. */
	[[nodiscard]] float get_max_speed() const { return max_speed; }

	/**
	 * @brief Enables physics processing at ready and steps the pawn every
	 * NOTIFICATION_PHYSICS_PROCESS.
	 *
	 * The step lives here instead of a _physics_process() override, so physics
	 * processing must be enabled by hand: the engine only delivers
	 * NOTIFICATION_PHYSICS_PROCESS while it is on.
	 */
	void _notification(int p_what);

	/**
	 * @brief Returns the speed the component applied by the latest physics frame.
	 *
	 * Derived from the distance the pawn actually moved during that frame,
	 * divided by its delta: a step cancelled by collision counts as 0, so the
	 * reading stays 0 while the pawn pushes against an obstacle even while
	 * input is held.
	 *
	 * @return The applied speed in pixels per second (up to @c max_speed),
	 *         0 while the pawn is blocked or stands still.
	 */
	[[nodiscard]] float get_current_speed() const { return current_speed; }

	/** @brief Sets the acceleration in pixels per second squared while an axis receives input. */
	void set_acceleration(float a) { acceleration = a; }
	/** @brief Returns the acceleration in pixels per second squared while an axis receives input. */
	[[nodiscard]] float get_acceleration() const { return acceleration; }

	/** @brief Sets the deceleration in pixels per second squared applied on an idle axis. */
	void set_friction(float fr) { friction = fr; }
	/** @brief Returns the deceleration in pixels per second squared applied on an idle axis. */
	[[nodiscard]] float get_friction() const { return friction; }

	/** @brief Sets the deceleration in pixels per second squared applied to external launch velocity. */
	void set_launch_friction(float fr) { launch_friction = fr; }
	/** @brief Returns the deceleration in pixels per second squared applied to external launch velocity. */
	[[nodiscard]] float get_launch_friction() const { return launch_friction; }

	/** @brief Sets the [0, 1] fraction of movement input honored while a launch impulse is active. */
	void set_launch_control_factor(float factor) { launch_control_factor = Math::clamp(factor, 0.0f, 1.0f); }
	/** @brief Returns the [0, 1] fraction of movement input honored while a launch impulse is active. */
	[[nodiscard]] float get_launch_control_factor() const { return launch_control_factor; }

	/** @brief Returns the remaining external launch velocity in pixels per second. */
	[[nodiscard]] Vector2 get_launch_velocity() const { return launch_velocity; }

	/** @brief Returns whether an external launch impulse is currently active. */
	[[nodiscard]] bool is_launching() const;

	/** @brief Enables or disables sliding the pawn around obstacle corners on a blocked step. */
	void set_enable_corner_correctness(bool flag) { enable_corner_correctness = flag; }
	/** @brief Returns whether a blocked step may slide the pawn around obstacle corners. */
	[[nodiscard]] bool get_enable_corner_correctness() const { return enable_corner_correctness; }

	/**
	 * @brief Immediately zeroes locomotion velocity, launch velocity, applied speed and queued pawn input.
	 *
	 * Called automatically on NOTIFICATION_EXIT_TREE so a pawn leaving the tree
	 * (e.g. room deactivation) does not carry stale momentum when it re-enters.
	 */
	void stop_movement();

	void set_aabb_path(const NodePath& path) { aabb_path = path; }
	[[nodiscard]] NodePath get_aabb_path() const { return aabb_path; }

	/**
	 * @brief Applies an external velocity impulse (in px/s) to the pawn.
	 *
	 * Impulses accumulate on @c launch_velocity, bypassing @c max_speed and
	 * decaying through @c launch_friction. Pass @p override_velocity as @c true
	 * to clear existing locomotion and launch momentum before applying @p v.
	 *
	 * @param v Launch velocity vector in pixels per second.
	 * @param override_velocity When @c true, clears current momentum before applying @p v.
	 */
	void launch(const Vector2& v, bool override_velocity = false);

	framework::physics::FAABB* get_aabb() const { return aabb; }
};

}	 // namespace fragile::top_down

#endif	// __FRAGILE_TOP_DOWN_MOVEMENT_COMPONENT_H__
