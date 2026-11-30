#include "fragile/top_down/top_down_movement_component.h"

#include "fragile/framework/pawn.h"
#include "fragile/utils/register_helper.h"

namespace fragile::top_down {

void FTopDownMovementComponent::_bind_methods() {
	ADD_FLOAT_PROPERTY(FTopDownMovementComponent, max_speed);
	ADD_METHOD(FTopDownMovementComponent, get_current_speed);
}

void FTopDownMovementComponent::_physics_process(double p_delta) {
	FInfo::_physics_process(p_delta);

	auto* parent = get_parent();
	if (auto* pawn = cast_to<framework::FPawn>(parent); pawn != nullptr) {
		const auto movement = pawn->consume_movement();
		current_speed = (movement.length() > 0.001) ? max_speed : 0.0f;	 // TODO: acceleration

		const auto target = pawn->get_position() + current_speed * p_delta * movement;
		pawn->set_position(target.round());	 // TODO: collision
	}
}

}	 // namespace fragile::top_down
