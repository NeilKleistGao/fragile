#include "fragile/top_down/top_down_controller.h"

#include "fragile/framework/pawn.h"
#include "fragile/utils/register_helper.h"

namespace fragile::top_down {

void FTopDownController::_bind_methods() {
	ADD_NAME_PROPERTY(FTopDownController, move_up_action, "action");
	ADD_NAME_PROPERTY(FTopDownController, move_down_action, "action");
	ADD_NAME_PROPERTY(FTopDownController, move_left_action, "action");
	ADD_NAME_PROPERTY(FTopDownController, move_right_action, "action");

	ADD_METHOD(FTopDownController, move_up, "type", "strength");
	ADD_METHOD(FTopDownController, move_down, "type", "strength");
	ADD_METHOD(FTopDownController, move_left, "type", "strength");
	ADD_METHOD(FTopDownController, move_right, "type", "strength");
}

void FTopDownController::move_up(FEnhancedInput::InputEventType type, float strength) const {
	if (type == FEnhancedInput::INPUT_STARTED) {
		controlled_pawn->set_direction(Vector2{ 0, -1 });
	}
	if (type == FEnhancedInput::INPUT_ONGOING) {
		controlled_pawn->set_direction(Vector2{ 0, -1 });
		controlled_pawn->add_movement_input(Vector2{ 0, -1 }, strength);
	}
}

void FTopDownController::move_down(FEnhancedInput::InputEventType type, float strength) const {
	if (type == FEnhancedInput::INPUT_STARTED) {
		controlled_pawn->set_direction(Vector2{ 0, 1 });
	}
	if (type == FEnhancedInput::INPUT_ONGOING) {
		controlled_pawn->set_direction(Vector2{ 0, 1 });
		controlled_pawn->add_movement_input(Vector2{ 0, 1 }, strength);
	}
}

void FTopDownController::move_left(FEnhancedInput::InputEventType type, float strength) const {
	if (type == FEnhancedInput::INPUT_STARTED) {
		controlled_pawn->set_direction(Vector2{ -1, 0 });
	}
	if (type == FEnhancedInput::INPUT_ONGOING) {
		controlled_pawn->set_direction(Vector2{ -1, 0 });
		controlled_pawn->add_movement_input(Vector2{ -1, 0 }, strength);
	}
}

void FTopDownController::move_right(FEnhancedInput::InputEventType type, float strength) const {
	if (type == FEnhancedInput::INPUT_STARTED) {
		controlled_pawn->set_direction(Vector2{ 1, 0 });
	}
	if (type == FEnhancedInput::INPUT_ONGOING) {
		controlled_pawn->set_direction(Vector2{ 1, 0 });
		controlled_pawn->add_movement_input(Vector2{ 1, 0 }, strength);
	}
}

void FTopDownController::control(framework::FPawn* pawn) {
	FPlayerController::control(pawn);

	input_component->bind_action(move_up_action, Callable{ this, "move_up" });
	input_component->bind_action(move_down_action, Callable{ this, "move_down" });
	input_component->bind_action(move_left_action, Callable{ this, "move_left" });
	input_component->bind_action(move_right_action, Callable{ this, "move_right" });

	// face to the screen by default
	controlled_pawn->set_direction(Vector2{ 0, 1 });
}

void FTopDownController::remove_control() {
	if (input_component != nullptr) {
		input_component->unbind_action(move_up_action, Callable{ this, "move_up" });
		input_component->unbind_action(move_down_action, Callable{ this, "move_down" });
		input_component->unbind_action(move_left_action, Callable{ this, "move_left" });
		input_component->unbind_action(move_right_action, Callable{ this, "move_right" });
	}

	FPlayerController::remove_control();
}

}	 // namespace fragile::top_down