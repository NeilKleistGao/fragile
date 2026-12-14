#ifndef __FRAGILE_TOP_DOWN_MOVEMENT_COMPONENT_H__
#define __FRAGILE_TOP_DOWN_MOVEMENT_COMPONENT_H__

#include "../framework/info.h"
#include "fragile/framework/physics/aabb.h"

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
 * actors (FLevel::hit_first with the pawn's collision_mask); a blocked step
 * cancels the velocity on that axis instead of moving. Parent it under an
 * FPawn to make the movement input gathered by a controller - typically
 * FTopDownController - take effect; it works with any source of movement
 * input.
 */
class FTopDownMovementComponent : public FInfo {
	GDCLASS(FTopDownMovementComponent, FInfo)

private:
	/** @brief Outcome of an empty step: no distance was requested (see move_and_collide()). */
	struct NoOp {};

	/** @brief Outcome of a free step: the full requested distance was moved. */
	struct Moved {
		/** @brief Distance actually moved along the step's axis, in pixels. */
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
	 * @brief Whether a blocked step may slide the pawn around obstacle corners.
	 *
	 * Assigned through the @c enable_corner_correctness property. When set,
	 * a step blocked at a single obstacle corner is followed by the sideways
	 * correction carried by the Blocked result - but only while no movement
	 * input is held on the other axis (see the physics step in _notification).
	 */
	bool enable_corner_correctness{ false };

	/** @brief Current velocity in pixels per second, clamped to max_speed. */
	Vector2 velocity{};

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
	 * @brief Advances the pawn along @p axis and applies the input acceleration.
	 *
	 * Steps by the axis' share of velocity (the previous frame's motion),
	 * then speeds the velocity up by @c movement * acceleration * delta; a
	 * step cancelled by a collision keeps the axis at zero velocity and skips
	 * that frame's acceleration. When the step is blocked and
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
	float move_along(framework::FPawn* pawn, const Vector2& axis, float movement, float delta, bool should_correct_at_corners);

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
	float apply_friction(framework::FPawn* pawn, const Vector2& axis, float delta, bool should_correct_at_corners);

	/**
	 * @brief Steps the pawn by @p distance unless its collision box would hit something.
	 *
	 * Sweeps the pawn's FAABB sensor points from their current position to
	 * the predicted one and casts every sweep against the current level with
	 * the pawn's collision_mask. When all sweeps are free (or the pawn has
	 * no FAABB) the full step is taken; otherwise the step is cut at the
	 * first contact and rolled back to the last whole-pixel position before
	 * it (snap_before_collision()), and the velocity share on @p axis is
	 * cancelled.
	 *
	 * @param pawn Pawn to move.
	 * @param axis Unit axis the step is taken along.
	 * @param distance Offset to step by, in pixels.
	 * @return A collision_result: NoOp for an empty step, Moved with @p
	 *         distance's length for a free step (also when the pawn has no
	 *         FAABB), Blocked with the distance actually moved after the
	 *         pixel rollback when a collision cut the step short - its
	 *         corner_correctness holds the sideways clearance of the
	 *         obstacle's corner.
	 */
	collision_result move_and_collide(framework::FPawn* pawn, const Vector2& axis, const Vector2& distance);

protected:
	static void _bind_methods();

public:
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

	/** @brief Enables or disables sliding the pawn around obstacle corners on a blocked step. */
	void set_enable_corner_correctness(bool flag) { enable_corner_correctness = flag; }
	/** @brief Returns whether a blocked step may slide the pawn around obstacle corners. */
	[[nodiscard]] bool get_enable_corner_correctness() const { return enable_corner_correctness; }

	void set_aabb_path(const NodePath& path) { aabb_path = path; }
	[[nodiscard]] NodePath get_aabb_path() const { return aabb_path; }
};

}	 // namespace fragile::top_down

#endif	// __FRAGILE_TOP_DOWN_MOVEMENT_COMPONENT_H__
