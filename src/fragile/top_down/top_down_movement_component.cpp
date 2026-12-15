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
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/core/print_string.hpp>

namespace fragile::top_down {

namespace {
/** @brief ProjectSettings key for the collision-resolution rounds of a movement step. */
constexpr const char* COLLISION_ITERATIONS_SETTING = "fragile/top down/collision iterations";

/** @brief Collision-resolution rounds used when the project setting is missing or invalid. */
constexpr int DEFAULT_COLLISION_ITERATIONS = 4;
}	 // namespace

void FTopDownMovementComponent::_bind_methods() {
	ADD_FLOAT_PROPERTY(FTopDownMovementComponent, max_speed);
	ADD_FLOAT_PROPERTY(FTopDownMovementComponent, acceleration);
	ADD_FLOAT_PROPERTY(FTopDownMovementComponent, friction);
	ADD_BOOL_PROPERTY(FTopDownMovementComponent, enable_corner_correctness);
	ADD_METHOD(FTopDownMovementComponent, get_current_speed);
	ADD_NODE_PATH_PROPERTY(FTopDownMovementComponent, aabb_path, "path");
}

void FTopDownMovementComponent::register_project_settings() {
	auto* ps = ProjectSettings::get_singleton();
	if (ps == nullptr) {
		print_error("cannot load project settings.");
		return;
	}

	utils::init_project_setting(*ps, COLLISION_ITERATIONS_SETTING, DEFAULT_COLLISION_ITERATIONS);

	if (utils::is_in_editor()) {
		ps->save();
	}
}

int FTopDownMovementComponent::get_collision_iterations() {
	const auto* ps = ProjectSettings::get_singleton();
	if (ps == nullptr || !ps->has_setting(COLLISION_ITERATIONS_SETTING)) {
		return DEFAULT_COLLISION_ITERATIONS;
	}

	const int iterations = ps->get_setting(COLLISION_ITERATIONS_SETTING);
	return iterations > 0 ? iterations : 1;
}

float FTopDownMovementComponent::move_along(framework::FPawn& pawn, const Vector2& axis, float movement, float delta, bool should_correct_at_corners) {
	const auto distance = delta * velocity.dot(axis) * axis;
	const auto& res = move_and_collide(pawn, axis, distance);
	if (const auto* pb = std::get_if<Blocked>(&res); pb != nullptr) {
		if (should_correct_at_corners) {
			pawn.set_position(pawn.get_position() + axis.orthogonal().abs() * pb->corner_correctness);
		}
		return pb->moved;
	}

	velocity += movement * axis * delta * acceleration;
	return distance.length();
}

float FTopDownMovementComponent::apply_friction(framework::FPawn& pawn, const Vector2& axis, float delta, bool should_correct_at_corners) {
	const auto distance = delta * velocity.dot(axis) * axis;
	const auto& res = move_and_collide(pawn, axis, distance);
	float moved = distance.length();
	if (const auto* pb = std::get_if<Blocked>(&res); pb != nullptr) {
		if (should_correct_at_corners) {
			pawn.set_position(pawn.get_position() + axis.orthogonal().abs() * pb->corner_correctness);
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

FTopDownMovementComponent::collision_result FTopDownMovementComponent::move_and_collide(framework::FPawn& pawn, const Vector2& axis, const Vector2& distance) {
	const float length = distance.length();
	if (length <= 0.0f) {
		return NoOp{};
	}

	if (aabb != nullptr) {
		Vector2 remaining_distance = distance;
		float moved = 0.0f;
		float correctness = 0.0f;
		const int iterations = get_collision_iterations();
		for (int iteration = 0; iteration < iterations; ++iteration) {
			const float remaining_length = remaining_distance.length();
			if (remaining_length <= 0.001f) {
				return Moved{ moved };
			}
			const auto direction = remaining_distance / remaining_length;

			const auto start = pawn.get_position();
			const auto predict_position = pawn.get_global_position() + remaining_distance;
			const auto old_sensors = aabb->get_sensor_points();
			const auto sensors = aabb->get_sensor_points(predict_position);
			const uint32_t mask = aabb->get_collision_mask();

			std::bitset<4> hit_masks;
			TypedArray<Vector2> contact_normals;
			float progress = 1.0f;
			bool blocked = false;
			for (int i = 0; i < old_sensors.size(); ++i) {
				const auto hits = framework::physics::FPhysicsWorld::get_singleton()->hit_all(old_sensors[i], sensors[i], mask);
				for (const auto& hit : hits) {
					const Ref<framework::physics::FHitResult> res = hit;
					if (res.is_null()) {
						continue;
					}

					const auto& normal = res->get_hit_normal();
					if (normal.dot(direction) >= -0.0001f) {
						continue;
					}

					const auto& target = res->get_hit_point();
					const float hit_progress = Math::clamp((target - old_sensors[i]).dot(direction) / remaining_length, 0.0f, 1.0f);
					if (hit_progress > progress + 0.0001f) {
						continue;
					}
					if (hit_progress < progress - 0.0001f) {
						progress = hit_progress;
						hit_masks.reset();
						contact_normals.clear();
					}
					blocked = true;
					hit_masks.set(i);
					bool known_normal = false;
					for (const Vector2 contact_normal : contact_normals) {
						if (contact_normal.dot(normal) > 0.9999f) {
							known_normal = true;
							break;
						}
					}
					if (!known_normal) {
						contact_normals.push_back(normal);
					}
				}
			}

			if (!blocked) {
				pawn.set_position(start + remaining_distance);
				moved += remaining_length;
				return Moved{ moved };
			}

			// Roll back to the last whole-pixel position before the contact.
			const auto stop = start + remaining_distance * progress;
			const auto snap = [](float from, float to) { return (to > from) ? Math::max(from, Math::ceil(to) - 1.0f) : Math::min(from, Math::floor(to) + 1.0f); };
			const Vector2 snapped{ snap(start.x, stop.x), snap(start.y, stop.y) };
			pawn.set_position(snapped);
			moved += (snapped - start).length();

			correctness = 0.0f;
			if (hit_masks.count() == 1) {
				const uint32_t index = utils::bit_index(hit_masks.to_ulong());
				const auto cur = old_sensors[index];
				const auto prev = old_sensors[(index + old_sensors.size() - 1) % old_sensors.size()];
				const auto next = old_sensors[(index + 1) % old_sensors.size()];
				if (Math::abs((prev - cur).dot(remaining_distance)) <= 0.001f) {
					correctness = (prev - cur).normalized().dot(axis.orthogonal().abs());
				}
				else {
					correctness = (next - cur).normalized().dot(axis.orthogonal().abs());
				}
			}

			const float consumed = Math::clamp((snapped - start).dot(direction) / remaining_length, 0.0f, 1.0f);
			remaining_distance *= 1.0f - consumed;
			for (const Vector2 normal : contact_normals) {
				remaining_distance = remaining_distance.slide(normal);
				if (const float into_surface = velocity.dot(normal); into_surface < 0.0f) {
					velocity -= normal * into_surface;
				}
			}
			if (remaining_distance.length() <= 0.001f) {
				return Blocked{ moved, correctness };
			}
		}

		return Blocked{ moved, correctness };
	}

	// no collision needs to be checked
	pawn.set_position(pawn.get_position() + distance);
	return Moved{ length };
}

void FTopDownMovementComponent::try_enter_areas(framework::FPawn& pawn) {
	if (aabb != nullptr) {
		const auto rect = aabb->get_rect();
		const uint32_t mask = aabb->get_collision_mask();

		for (const auto& p : entered_areas) {
			entered_areas[p.key] = false;
		}

		const auto areas = framework::physics::FPhysicsWorld::get_singleton()->detect_all(rect, mask);
		for (const auto& node : areas) {
			if (auto* collider = cast_to<framework::physics::FCollider>(node); collider != nullptr) {
				if (!entered_areas.has(collider->get_instance_id())) {
					entered_areas.insert(collider->get_instance_id(), true);
					collider->emit_actor_entered_signal(&pawn, true);
				}
				else {
					entered_areas[collider->get_instance_id()] = true;
				}
			}
		}

		TypedArray<uint64_t> dead_index{};
		for (const auto& p : entered_areas) {
			if (!p.value) {
				if (auto* area = cast_to<framework::physics::FCollider>(ObjectDB::get_instance(p.key)); area != nullptr) {
					area->emit_actor_entered_signal(&pawn, false);
				}

				dead_index.push_back(p.key);
			}
		}

		for (const uint64_t id : dead_index) {
			entered_areas.erase(id);
		}
	}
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

			const float delta = Math::min(static_cast<float>(get_physics_process_delta_time()), 1 / 60.0f);
			float moved_x = 0.0f;
			float moved_y = 0.0f;
			if (auto* pawn = cast_to<framework::FPawn>(get_actor()); pawn != nullptr) {
				const auto movement = pawn->consume_movement();
				if (Math::abs(movement.x) <= 0.001 && Math::abs(velocity.x) > 0.0f) {
					moved_x = apply_friction(*pawn, -(velocity.x * Vector2{ 1.0f, 0.0f }).normalized(), delta, enable_corner_correctness && Math::abs(movement.y) <= 0.001f);
				}
				else {
					moved_x = move_along(*pawn, Vector2{ 1.0f, 0.0f }, movement.x, delta, enable_corner_correctness && Math::abs(movement.y) <= 0.001f);
				}

				if (Math::abs(movement.y) <= 0.001 && Math::abs(velocity.y) > 0.0f) {
					moved_y = apply_friction(*pawn, -(velocity.y * Vector2{ 0.0f, 1.0f }).normalized(), delta, enable_corner_correctness && Math::abs(movement.x) <= 0.001f);
				}
				else {
					moved_y = move_along(*pawn, Vector2{ 0.0f, 1.0f }, movement.y, delta, enable_corner_correctness && Math::abs(movement.x) <= 0.001f);
				}

				try_enter_areas(*pawn);
			}

			current_speed = delta > 0.0f ? Vector2{ moved_x, moved_y }.length() / delta : 0.0f;

			if (const float speed = velocity.length(); speed > max_speed) {
				velocity *= max_speed / speed;
			}
		} break;
	}
}

}	 // namespace fragile::top_down
