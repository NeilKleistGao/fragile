#include "fragile/top_down/top_down_movement_component.h"

#include "fragile/framework/level.h"
#include "fragile/framework/pawn.h"
#include "fragile/framework/physics/aabb.h"
#include "fragile/framework/world.h"
#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"

#include <algorithm>

namespace fragile::top_down {

void FTopDownMovementComponent::_bind_methods() {
	ADD_FLOAT_PROPERTY(FTopDownMovementComponent, max_speed);
	ADD_FLOAT_PROPERTY(FTopDownMovementComponent, acceleration);
	ADD_FLOAT_PROPERTY(FTopDownMovementComponent, friction);
	ADD_METHOD(FTopDownMovementComponent, get_current_speed);
}

float FTopDownMovementComponent::move_along(framework::FPawn* pawn, const Vector2& axis, float movement, float delta) {
	const auto distance = delta * velocity.dot(axis) * axis;
	const float moved = move_and_collide(pawn, axis, distance);
	// A blocked step (nothing moved although the step was non-zero) cancels the
	// axis velocity and suppresses this frame's acceleration; a zero-length step
	// at standstill still lets the input accelerate the pawn.
	if (moved > 0.0f || distance.length() <= 0.0f) {
		velocity += movement * axis * delta * acceleration;
	}
	return moved;
}

float FTopDownMovementComponent::apply_friction(framework::FPawn* pawn, const Vector2& axis, float delta) {
	const auto distance = delta * velocity.dot(axis) * axis;
	const float moved = move_and_collide(pawn, axis, distance);
	// clamp to 0
	if (const auto new_velocity = velocity + axis * delta * friction; new_velocity.dot(axis) * velocity.dot(axis) <= 0.0f) {
		velocity -= velocity.dot(axis) * axis;
	}
	else {
		velocity = new_velocity;
	}
	return moved;
}

float FTopDownMovementComponent::move_and_collide(framework::FPawn* pawn, const Vector2& axis, const Vector2& distance) {
	const float length = distance.length();
	if (length <= 0.0f) {
		return 0.0f;
	}

	if (const auto* aabb = pawn->get_aabb(); aabb != nullptr) {
		const auto predict_position = pawn->get_global_position() + distance;
		const auto sensors = aabb->get_sensor_points(predict_position);
		uint32_t mask = pawn->get_collision_mask();
		const bool succ = std::all_of(sensors.begin(), sensors.end(), [mask](const Vector2& p) {
			return framework::FWorld::get_current_world()->get_current_level()->hit_first(p, mask).is_null();
		});
		if (succ) {
			pawn->set_position(pawn->get_position() + distance);
		}
		else {
			velocity -= velocity.dot(axis) * axis;
			return 0.0f;
		}
	}
	else {	// no collision needs to be checked
		pawn->set_position(pawn->get_position() + distance);
	}

	return length;
}

void FTopDownMovementComponent::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_READY: {
			// NOTIFICATION_PHYSICS_PROCESS is only delivered while physics processing is on.
			set_physics_process(true);
		} break;

		case NOTIFICATION_PHYSICS_PROCESS: {
			FRAGILE_RUNTIME_API;

			auto* parent = get_parent();
			const float delta = Math::min(static_cast<float>(get_physics_process_delta_time()), 1 / 60.0f);
			float moved_x = 0.0f;
			float moved_y = 0.0f;
			if (auto* pawn = cast_to<framework::FPawn>(parent); pawn != nullptr) {
				const auto movement = pawn->consume_movement();
				if (Math::abs(movement.x) <= 0.001 && Math::abs(velocity.x) > 0.0f) {
					moved_x = apply_friction(pawn, -(velocity.x * Vector2{ 1.0f, 0.0f }).normalized(), delta);
				}
				else {
					moved_x = move_along(pawn, Vector2{ 1.0f, 0.0f }, movement.x, delta);
				}

				if (Math::abs(movement.y) <= 0.001 && Math::abs(velocity.y) > 0.0f) {
					moved_y = apply_friction(pawn, -(velocity.y * Vector2{ 0.0f, 1.0f }).normalized(), delta);
				}
				else {
					moved_y = move_along(pawn, Vector2{ 0.0f, 1.0f }, movement.y, delta);
				}
			}


			current_speed = delta > 0.0f ? Vector2{ moved_x, moved_y }.length() / delta : 0.0f;

			if (const float speed = velocity.length(); speed > max_speed) {
				velocity *= max_speed / speed;
			}
		} break;
	}
}

}	 // namespace fragile::top_down
