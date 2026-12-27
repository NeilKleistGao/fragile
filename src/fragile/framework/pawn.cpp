
#include "fragile/framework/pawn.h"

#include "fragile/framework/ai_controller.h"
#include "fragile/framework/controller.h"
#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"
#include "fragile/utils/type_check.h"

namespace fragile::framework {

void FPawn::_bind_methods() {
	ADD_METHOD(FPawn, get_controller);
	ADD_METHOD(FPawn, get_direction);
	ADD_METHOD(FPawn, get_ai_controller);

	GDVIRTUAL_BIND(_setup_input_component, "ic");

	ADD_BOOL_PROPERTY(FPawn, is_ai_controlled);
}

FController* FPawn::get_controller() const {
	return controller;
}

FAIController* FPawn::get_ai_controller() const {
	return cast_to<FAIController>(controller);
}

void FPawn::on_input_component_setup(FInputComponent* ic) {
	GDVIRTUAL_CALL(_setup_input_component, ic);
}

void FPawn::add_movement_input(const Vector2& direction, const float scale) {
	movement += direction.normalized() * scale;
}

Vector2 FPawn::consume_movement() {
	const auto res = movement;
	movement.zero();
	return res;
}

void FPawn::set_direction(Vector2 d) {
	if (controller != nullptr && controller->is_direction_locked()) {
		return;
	}

	direction = d;
}

void FPawn::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_PREDELETE: {
			// The scene tree frees the pawn; drop both ends of the possession relation
			// so the controller cannot reach this node afterwards.
			if (controller != nullptr) {
				controller->remove_control();
				controller = nullptr;
			}
		} break;
		case NOTIFICATION_ENTER_TREE: {
			FRAGILE_RUNTIME_API;
			if (!is_ai_controlled || controller != nullptr) {
				break;
			}

			auto* ai_controller = utils::get_first_child_of<FAIController>(this);
			if (ai_controller == nullptr) {
				ai_controller = memnew(FAIController);
				add_child(ai_controller);
			}
			ai_controller->control(this);
		} break;
		case NOTIFICATION_EXIT_TREE: {
			movement.zero();
		} break;
	}
}

}	 // namespace fragile::framework
