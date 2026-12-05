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
	ADD_METHOD(FTopDownMovementComponent, get_current_speed);
}

void FTopDownMovementComponent::_physics_process(double p_delta) {
	FInfo::_physics_process(p_delta);

	FRAGILE_RUNTIME_API;

	auto* parent = get_parent();
	if (auto* pawn = cast_to<framework::FPawn>(parent); pawn != nullptr) {
		const auto movement = pawn->consume_movement();
		current_speed = (movement.length() > 0.001) ? max_speed : 0.0f;	 // TODO: acceleration

		const auto next = pawn->get_global_position() + pawn->get_global_scale() * current_speed * p_delta * movement;
		if (const auto* aabb = pawn->get_aabb(); aabb != nullptr) {
			const auto sensors = aabb->get_sensor_points(next);
			uint32_t mask = pawn->get_collision_mask();
			const bool succ = std::all_of(sensors.begin(), sensors.end(), [mask](const Vector2& p) {
				return framework::FWorld::get_current_world()->get_current_level()->hit_first(p, mask).is_null();
			});
			if (succ) {
				const auto target = pawn->get_position() + current_speed * p_delta * movement;
				pawn->set_position(target.round());
			}
			else {
				current_speed = 0.0f;
			}
		}
		else {
			const auto target = pawn->get_position() + current_speed * p_delta * movement;
			pawn->set_position(target.round());
		}
	}
}

}	 // namespace fragile::top_down
