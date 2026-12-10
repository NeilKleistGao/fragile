
#include "fragile/framework/player_controller.h"

#include "fragile/framework/pawn.h"
#include "fragile/utils/register_helper.h"

namespace fragile::framework {

void FPlayerController::_bind_methods() {
	ADD_METHOD(FPlayerController, get_player_state);
}

void FPlayerController::_notification(int p_what) {
	FController::_notification(p_what);
	if (p_what == NOTIFICATION_PREDELETE) {
		player_state = nullptr;
	}
}

void FPlayerController::control(FPawn* pawn) {
	FController::control(pawn);

	if (controlled_pawn == nullptr) {
		return;
	}

	input_component = memnew(FInputComponent);
	controlled_pawn->add_child(input_component);
	controlled_pawn->on_input_component_setup(input_component);
}

void FPlayerController::remove_control() {
	if (controlled_pawn == nullptr) {
		return;
	}

	if (input_component != nullptr) {
		if (input_component->get_parent() == controlled_pawn) {
			controlled_pawn->remove_child(input_component);
		}
		else {
			print_error("inconsistent input component.");
		}

		input_component->queue_free();
		input_component = nullptr;
	}

	FController::remove_control();
}

void FPlayerController::set_player_state(FPlayerState* state) {
	if (player_state != nullptr) {
		remove_child(player_state);
	}

	player_state = state;
	if (player_state->get_parent() == nullptr) {
		add_child(player_state);
	}
	else {
		print_error("unexpected player state object.");
	}
}

}	 // namespace fragile::framework
