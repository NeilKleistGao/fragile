#ifndef __FRAGILE_TOP_DOWN_MOVEMENT_COMPONENT_H__
#define __FRAGILE_TOP_DOWN_MOVEMENT_COMPONENT_H__

#include "../framework/info.h"

namespace fragile::top_down {

using FInfo = framework::FInfo;

/**
 * @brief Moves its parent pawn by the movement input accumulated on it.
 *
 * Every physics frame the component drains FPawn::consume_movement() and
 * advances the pawn by @c max_speed * delta * movement, rounded to whole
 * pixels (no collision handling yet). Parent it under an FPawn to make the
 * movement input gathered by a controller - typically FTopDownController -
 * take effect; it works with any source of movement input.
 */
class FTopDownMovementComponent : public FInfo {
	GDCLASS(FTopDownMovementComponent, FInfo)

private:
	/** @brief Movement speed in pixels per second at full input strength. */
	float max_speed{ 100.0f };

	/**
	 * @brief Speed in pixels per second applied by the latest physics frame.
	 *
	 * Snaps between @c max_speed (while the pawn has movement input
	 * accumulated) and 0 (while it stands still). A placeholder until
	 * acceleration lands (see the TODO in the implementation), so the speed
	 * steps instead of ramping.
	 */
	float current_speed{ 0.0f };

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
	 * @return @c max_speed while the pawn is moving, 0 while it stands still.
	 */
	[[nodiscard]] float get_current_speed() const { return current_speed; }
};

}	 // namespace fragile::top_down

#endif	// __FRAGILE_TOP_DOWN_MOVEMENT_COMPONENT_H__
