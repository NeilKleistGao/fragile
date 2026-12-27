#include "fragile/framework/physics/shape_collider.h"

#include "fragile/utils/register_helper.h"

namespace fragile::framework::physics {

void FShapeCollider::_bind_methods() {
	ADD_SHAPE2D_PROPERTY(FShapeCollider, shape, "s");
	ADD_COLOR_PROPERTY(FShapeCollider, debug_color, "color");

	ADD_SIGNAL(MethodInfo("on_actor_entered", PropertyInfo(Variant::OBJECT, "actor", PROPERTY_HINT_NODE_TYPE, "FActor", PROPERTY_USAGE_DEFAULT, "FActor")));
	ADD_SIGNAL(MethodInfo("on_actor_exited", PropertyInfo(Variant::OBJECT, "actor", PROPERTY_HINT_NODE_TYPE, "FActor", PROPERTY_USAGE_DEFAULT, "FActor")));
}

void FShapeCollider::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_READY: {
			listen_to_shape_change();
			queue_redraw();
		} break;
	}
}

bool FShapeCollider::detect_aabb(const Rect2& aabb, uint32_t mask) const {
	return (mask & get_collision_layer()) != 0 && (get_collision_mode() & QUERY_ONLY) != 0 && intersects_aabb(aabb);
}

void FShapeCollider::emit_actor_entered_signal(FActor* actor, bool is_entered) {
	emit_signal(is_entered ? StringName{ "on_actor_entered" } : StringName{ "on_actor_exited" }, actor);
}

bool FShapeCollider::intersects_aabb([[maybe_unused]] const Rect2& aabb) const {
	return false;
}

}	 // namespace fragile::framework::physics
