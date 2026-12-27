#include "fragile/framework/ai_controller.h"

#include "fragile/framework/pawn.h"
#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"
#include "fragile/utils/type_check.h"

namespace fragile::framework {

void FAIController::try_to_move() {
	if (const auto* target = std::get_if<ActorTarget>(&move_target); target != nullptr) {
		if (const auto* actor = cast_to<FActor>(ObjectDB::get_instance(target->actor_id)); actor != nullptr && actor->is_inside_tree()) {
			try_to_move(actor->get_global_position());
		}
		else {
			clear_move_target();
		}
	}
	else if (const auto* point = std::get_if<PointTarget>(&move_target); point != nullptr) {
		try_to_move(point->position);
	}
}

void FAIController::try_to_move(const Vector2& target) const {
	if (navi_agent == nullptr || controlled_pawn == nullptr) {
		return;
	}

	navi_agent->set_target_position(target);
	const auto& next = navi_agent->get_next_path_position();
	const auto& input = (next - controlled_pawn->get_global_position()).normalized();
	controlled_pawn->add_movement_input(input, 1.0f);
	if (Math::abs(input.x) >= Math::abs(input.y)) {
		controlled_pawn->set_direction(Vector2{ input.x, 0 }.normalized());
	}
	else {
		controlled_pawn->set_direction(Vector2{ 0, input.y }.normalized());
	}
}

void FAIController::_bind_methods() {
	ADD_METHOD(FAIController, move_to_actor, "actor");
	ADD_METHOD(FAIController, move_to_point, "point");
	ADD_METHOD(FAIController, clear_move_target);
	ADD_METHOD(FAIController, stop_brain);
	ADD_METHOD(FAIController, resume_brain);
}

void FAIController::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_READY: {
			if (get_parent() != nullptr) {
				navi_agent = utils::init_with<NavigationAgent2D>(get_parent(), "NaviAgent");
			}

			FRAGILE_RUNTIME_API;
			set_physics_process(true);
			if (navi_agent == nullptr) {
				navi_agent = utils::get_first_child_of<NavigationAgent2D>(get_parent());
			}
			if (navi_agent == nullptr) {
				print_error("No navigation agent found.");
			}
		} break;
		case NOTIFICATION_EXIT_TREE: {
			clear_move_target();
		} break;
		case NOTIFICATION_PREDELETE: {
			clear_move_target();
			navi_agent = nullptr;
		} break;
		case NOTIFICATION_PHYSICS_PROCESS: {
			if (!is_stopped) {
				try_to_move();
			}
		} break;
	}
}

void FAIController::move_to_actor(FActor* target) {
	if (target == nullptr) {
		print_error("Null move target actor.");
		return;
	}

	move_target = ActorTarget{ target->get_instance_id() };
}
void FAIController::move_to_point(const Vector2& point) {
	move_target = PointTarget{ point };
}

void FAIController::clear_move_target() {
	move_target = NoTarget{};
}

}	 // namespace fragile::framework
