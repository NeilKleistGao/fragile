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

void FTopDownMovementComponent::move_along(framework::FPawn* pawn, const Vector2& axis, float movement, float delta) {
	const auto distance = delta * velocity.dot(axis) * axis;
	move_and_collide(pawn, axis, distance);
	velocity += movement * axis * delta * acceleration;
	if (const float current_speed = velocity.length(); current_speed > max_speed) {
		velocity *= max_speed / current_speed;
	}
}

void FTopDownMovementComponent::apply_friction(framework::FPawn* pawn, const Vector2& axis, float delta) {
	const auto distance = delta * velocity.dot(axis) * axis;
	move_and_collide(pawn, axis, distance);
	// clamp to 0
	if (const auto new_velocity = velocity + axis * delta * friction; new_velocity.dot(axis) * velocity.dot(axis) < 0.0f) {
		velocity -= velocity.dot(axis) * axis;
	}
	else {
		velocity = new_velocity;
	}
}

void FTopDownMovementComponent::move_and_collide(framework::FPawn* pawn, const Vector2& axis, const Vector2& distance) {
	if (const float length = distance.length(); length <= 0.0f) {
		return;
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
		}
	}
	else {	// no collision needs to be checked
		pawn->set_position(pawn->get_position() + distance);
	}
}

void FTopDownMovementComponent::_physics_process(double p_delta) {
	FInfo::_physics_process(p_delta);

	FRAGILE_RUNTIME_API;

	auto* parent = get_parent();
	const float delta = Math::min(static_cast<float>(p_delta), 1 / 60.0f);
	if (auto* pawn = cast_to<framework::FPawn>(parent); pawn != nullptr) {
		const auto movement = pawn->consume_movement();
		if (Math::abs(movement.x) <= 0.001 && Math::abs(velocity.x) > 0.0f) {
			apply_friction(pawn, -(velocity.x * Vector2{ 1.0f, 0.0f }).normalized(), delta);
		}
		else {
			move_along(pawn, Vector2{ 1.0f, 0.0f }, movement.x, delta);
		}

		if (Math::abs(movement.y) <= 0.001 && Math::abs(velocity.y) > 0.0f) {
			apply_friction(pawn, -(velocity.y * Vector2{ 0.0f, 1.0f }).normalized(), delta);
		}
		else {
			move_along(pawn, Vector2{ 0.0f, 1.0f }, movement.y, delta);
		}
	}
}

}	 // namespace fragile::top_down
