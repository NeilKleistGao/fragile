#include "fragile/framework/teleporter.h"

#include "fragile/framework/level.h"
#include "fragile/framework/pawn.h"
#include "fragile/framework/physics/aabb.h"
#include "fragile/framework/player_controller.h"
#include "fragile/framework/world.h"
#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"
#include "fragile/utils/type_check.h"

namespace fragile::framework {

void FTeleporter::_bind_methods() {
	ADD_INT_PROPERTY(FTeleporter, target_placeholder);
	ADD_VEC2_PROPERTY(FTeleporter, push_distance);

	ADD_METHOD(FTeleporter, handle_player_entered, "actor");
}

void FTeleporter::_notification(int p_what) {
	if (p_what == NOTIFICATION_READY) {
		area = utils::init_with<physics::FAABB>(this, "Box");
		if (area == nullptr) {
			area = utils::get_first_child_of<physics::FAABB>(this);
		}

		area->set_collision_mode(physics::FCollider::QUERY_ONLY);

		FRAGILE_RUNTIME_API;
		area->connect("on_actor_entered", Callable{ this, "handle_player_entered" });
	}
	else if (p_what == NOTIFICATION_PREDELETE) {
		if (area != nullptr) {
			area->disconnect("on_actor_entered", Callable{ this, "handle_player_entered" });
			area = nullptr;
		}
	}
}

void FTeleporter::handle_player_entered(FActor* actor) const {
	const auto* pawn = cast_to<FPawn>(actor);
	if (pawn == nullptr) {
		return;
	}

	const auto* controller = cast_to<FPlayerController>(pawn->get_controller());
	if (controller == nullptr) {
		return;
	}

	if (controller->get_input_component()->is_input_enabled()) {
		FWorld::get_current_world()->get_current_level()->teleport(target_placeholder, push_distance);
	}
}

}	 // namespace fragile::framework
