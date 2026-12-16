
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

	GDVIRTUAL_BIND(_setup_input_component, "ic");

	ADD_BOOL_PROPERTY(FPawn, is_ai_controlled);
}

FController* FPawn::get_controller() const {
	return controller;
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
		case NOTIFICATION_READY: {
			FRAGILE_RUNTIME_API;
			if (is_ai_controlled) {
				controller = utils::get_first_child_of<FAIController>(get_parent());
				if (controller == nullptr) {
					controller = memnew(FAIController);
					controller->control(this);
					add_child(controller);	// when the pawn is ready, the level is not.
				}
			}
		} break;
	}
}

}	 // namespace fragile::framework
