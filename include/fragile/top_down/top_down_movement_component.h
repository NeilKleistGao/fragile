#ifndef __FRAGILE_TOP_DOWN_MOVEMENT_COMPONENT_H__
#define __FRAGILE_TOP_DOWN_MOVEMENT_COMPONENT_H__

#include "../framework/info.h"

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

	/** @brief Current velocity in pixels per second, clamped to max_speed. */
	Vector2 velocity{};

	/**
	 * @brief Advances the pawn along @p axis and applies the input acceleration.
	 *
	 * Steps by the axis' share of velocity (the previous frame's motion),
	 * then speeds the velocity up by @c movement * acceleration * delta and
	 * clamps the resulting speed to max_speed.
	 *
	 * @param pawn Pawn to move.
	 * @param axis Unit axis to move along (X or Y).
	 * @param movement Movement input strength on @p axis.
	 * @param delta Physics-frame delta in seconds.
	 */
	void move_along(framework::FPawn* pawn, const Vector2& axis, float movement, float delta);

	/**
	 * @brief Advances the pawn along @p axis and brakes its velocity on it.
	 *
	 * Steps by the axis' share of velocity, then decelerates by
	 * @c friction * delta, stopping at zero velocity instead of reversing.
	 * Used on an axis whose movement input went idle.
	 *
	 * @param pawn Pawn to move.
	 * @param axis Unit axis to move along, pointing against the velocity.
	 * @param delta Physics-frame delta in seconds.
	 */
	void apply_friction(framework::FPawn* pawn, const Vector2& axis, float delta);

	/**
	 * @brief Steps the pawn by @p distance unless its collision box would hit something.
	 *
	 * Probes the pawn's FAABB sensor points at the predicted position
	 * against the current level with the pawn's collision_mask. When all
	 * probes are free (or the pawn has no FAABB) the step is taken;
	 * otherwise the velocity share on @p axis is cancelled and the pawn
	 * stays.
	 *
	 * @param pawn Pawn to move.
	 * @param axis Unit axis the step is taken along.
	 * @param distance Offset to step by, in pixels.
	 */
	void move_and_collide(framework::FPawn* pawn, const Vector2& axis, const Vector2& distance);

protected:
	static void _bind_methods();

public:
	/** @brief Sets the movement speed in pixels per second. */
	void set_max_speed(float v) { max_speed = v; }
	/** @brief Returns the movement speed in pixels per second. */
	[[nodiscard]] float get_max_speed() const { return max_speed; }

	void _physics_process(double p_delta) override;

	/**
	 * @brief Returns the speed the component applied by the latest frame.
	 *
	 * @return The current speed in pixels per second (up to @c max_speed),
	 *         0 while the pawn stands still.
	 */
	[[nodiscard]] float get_current_speed() const { return velocity.length(); }

	/** @brief Sets the acceleration in pixels per second squared while an axis receives input. */
	void set_acceleration(float a) { acceleration = a; }
	/** @brief Returns the acceleration in pixels per second squared while an axis receives input. */
	[[nodiscard]] float get_acceleration() const { return acceleration; }

	/** @brief Sets the deceleration in pixels per second squared applied on an idle axis. */
	void set_friction(float fr) { friction = fr; }
	/** @brief Returns the deceleration in pixels per second squared applied on an idle axis. */
	[[nodiscard]] float get_friction() const { return friction; }
};

}	 // namespace fragile::top_down

#endif	// __FRAGILE_TOP_DOWN_MOVEMENT_COMPONENT_H__
