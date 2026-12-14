#include "fragile/top_down/top_down_movement_component.h"

#include "fragile/framework/level.h"
#include "fragile/framework/pawn.h"
#include "fragile/framework/physics/aabb.h"
#include "fragile/framework/physics/physics_world.h"
#include "fragile/framework/world.h"
#include "fragile/utils/editor.h"
#include "fragile/utils/math.h"
#include "fragile/utils/register_helper.h"

#include <algorithm>
#include <bitset>

namespace fragile::top_down {

void FTopDownMovementComponent::_bind_methods() {
	ADD_FLOAT_PROPERTY(FTopDownMovementComponent, max_speed);
	ADD_FLOAT_PROPERTY(FTopDownMovementComponent, acceleration);
	ADD_FLOAT_PROPERTY(FTopDownMovementComponent, friction);
	ADD_BOOL_PROPERTY(FTopDownMovementComponent, enable_corner_correctness);
	ADD_METHOD(FTopDownMovementComponent, get_current_speed);
	ADD_NODE_PATH_PROPERTY(FTopDownMovementComponent, aabb_path, "path");
}

float FTopDownMovementComponent::move_along(framework::FPawn* pawn, const Vector2& axis, float movement, float delta, bool should_correct_at_corners) {
	const auto distance = delta * velocity.dot(axis) * axis;
	const auto& res = move_and_collide(pawn, axis, distance);
	if (const auto* pb = std::get_if<Blocked>(&res); pb != nullptr) {
		if (should_correct_at_corners) {
			pawn->set_position(pawn->get_position() + axis.orthogonal().abs() * pb->corner_correctness);
		}
		return pb->moved;
	}

	velocity += movement * axis * delta * acceleration;
	return distance.length();
}

float FTopDownMovementComponent::apply_friction(framework::FPawn* pawn, const Vector2& axis, float delta, bool should_correct_at_corners) {
	const auto distance = delta * velocity.dot(axis) * axis;
	const auto& res = move_and_collide(pawn, axis, distance);
	float moved = distance.length();
	if (const auto* pb = std::get_if<Blocked>(&res); pb != nullptr) {
		if (should_correct_at_corners) {
			pawn->set_position(pawn->get_position() + axis.orthogonal().abs() * pb->corner_correctness);
		}
		moved = pb->moved;
	}

	// clamp to 0
	if (const auto new_velocity = velocity + axis * delta * friction; new_velocity.dot(axis) * velocity.dot(axis) <= 0.0f) {
		velocity -= velocity.dot(axis) * axis;
	}
	else {
		velocity = new_velocity;
	}
	return moved;
}

FTopDownMovementComponent::collision_result FTopDownMovementComponent::move_and_collide(framework::FPawn* pawn, const Vector2& axis, const Vector2& distance) {
	const float length = distance.length();
	if (length <= 0.0f) {
		return NoOp{};
	}

	if (aabb != nullptr) {
		const auto predict_position = pawn->get_global_position() + distance;
		const auto old_sensors = aabb->get_sensor_points();
		const auto sensors = aabb->get_sensor_points(predict_position);
		const uint32_t mask = aabb->get_collision_mask();

		std::bitset<4> hit_masks;
		float progress = 1.0f;
		for (int i = 0; i < old_sensors.size(); ++i) {
			const auto res = framework::physics::FPhysicsWorld::get_singleton()->hit_first(old_sensors[i], sensors[i], mask);
			if (res.is_null()) {
				continue;
			}

			hit_masks.set(i);
			const auto& target = res->get_hit_point();
			progress = Math::min(progress, (target - old_sensors[i]).length() / length);
		}

		if (progress < 1.0f) {
			velocity -= velocity.dot(axis) * axis;
			// Roll back to the last whole-pixel position before the contact.
			const auto start = pawn->get_position();
			const auto stop = start + distance * progress;
			const auto snap = [](float from, float to) { return (to > from) ? Math::max(from, Math::ceil(to) - 1.0f) : Math::min(from, Math::floor(to) + 1.0f); };
			const Vector2 snapped{ snap(start.x, stop.x), snap(start.y, stop.y) };
			pawn->set_position(snapped);

			float correctness = 0.0f;
			if (hit_masks.count() == 1) {
				const uint32_t index = utils::bit_index(hit_masks.to_ulong());
				const auto cur = old_sensors[index];
				const auto prev = old_sensors[(index + old_sensors.size() - 1) % old_sensors.size()];
				const auto next = old_sensors[(index + 1) % old_sensors.size()];
				if (Math::abs((prev - cur).dot(distance)) <= 0.001f) {
					correctness = (prev - cur).normalized().dot(axis.orthogonal().abs());
				}
				else {
					correctness = (next - cur).normalized().dot(axis.orthogonal().abs());
				}
			}

			return Blocked{ (snapped - start).length(), correctness };
		}

		pawn->set_position(pawn->get_position() + distance);
		return Moved{ length };
	}

	// no collision needs to be checked
	pawn->set_position(pawn->get_position() + distance);
	return Moved{ length };
}

void FTopDownMovementComponent::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_READY: {
			FRAGILE_RUNTIME_API;
			// NOTIFICATION_PHYSICS_PROCESS is only delivered while physics processing is on.
			set_physics_process(true);
			aabb = get_node<framework::physics::FAABB>(aabb_path);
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
					moved_x = apply_friction(pawn, -(velocity.x * Vector2{ 1.0f, 0.0f }).normalized(), delta, enable_corner_correctness && Math::abs(movement.y) <= 0.001f);
				}
				else {
					moved_x = move_along(pawn, Vector2{ 1.0f, 0.0f }, movement.x, delta, enable_corner_correctness && Math::abs(movement.y) <= 0.001f);
				}

				if (Math::abs(movement.y) <= 0.001 && Math::abs(velocity.y) > 0.0f) {
					moved_y = apply_friction(pawn, -(velocity.y * Vector2{ 0.0f, 1.0f }).normalized(), delta, enable_corner_correctness && Math::abs(movement.x) <= 0.001f);
				}
				else {
					moved_y = move_along(pawn, Vector2{ 0.0f, 1.0f }, movement.y, delta, enable_corner_correctness && Math::abs(movement.x) <= 0.001f);
				}
			}

			current_speed = delta > 0.0f ? Vector2{ moved_x, moved_y }.length() / delta : 0.0f;
			// TODO: trigger detection here?

			if (const float speed = velocity.length(); speed > max_speed) {
				velocity *= max_speed / speed;
			}
		} break;
	}
}

}	 // namespace fragile::top_down
