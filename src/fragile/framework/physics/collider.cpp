#include "fragile/framework/physics/collider.h"

#include "fragile/framework/physics/physics_world.h"
#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"

namespace fragile::framework::physics {

void FCollider::_bind_methods() {
	BIND_ENUM_CONSTANT(NO_COLLISION);
	BIND_ENUM_CONSTANT(QUERY_ONLY);
	BIND_ENUM_CONSTANT(COLLISION_ONLY);
	BIND_ENUM_CONSTANT(QUERY_AND_COLLISION);

	ADD_ENUM_PROPERTY(FCollider, collision_mode, "mode", "NoCollision,QueryOnly,CollisionOnly,QueryAndCollision");

	ADD_SHAPE2D_PROPERTY(FCollider, shape, "s");
	ADD_COLOR_PROPERTY(FCollider, debug_color, "color");

	ADD_PHYSICS2D_PROPERTY(FCollider, collision_layer, "layer");
	ADD_PHYSICS2D_PROPERTY(FCollider, collision_mask, "mask");

	ADD_SIGNAL(MethodInfo("on_actor_entered", PropertyInfo(Variant::OBJECT, "actor", PROPERTY_HINT_NODE_TYPE, "FActor", PROPERTY_USAGE_DEFAULT, "FActor")));
	ADD_SIGNAL(MethodInfo("on_actor_exited", PropertyInfo(Variant::OBJECT, "actor", PROPERTY_HINT_NODE_TYPE, "FActor", PROPERTY_USAGE_DEFAULT, "FActor")));
}

StringName FCollider::get_shape_class_name() const {
	return "";
}

void FCollider::listen_to_shape_change() {
	if (const auto cb = Callable{ this, "queue_redraw" }; !shape.is_null() && shape.is_valid() && !shape->is_connected("changed", cb)) {
		shape->connect("changed", cb);
	}
}

void FCollider::set_shape(const Ref<Shape2D>& s) {
	if (s.is_null() || (s.is_valid() && s->is_class(get_shape_class_name()))) {
		if (!shape.is_null() && shape.is_valid()) {
			shape->disconnect("changed", Callable{ this, "queue_redraw" });
		}
		shape = s;
		listen_to_shape_change();
	}
	else {
		print_error(String{ "Only " } + get_shape_class_name() + String{ " is acceptable." });
	}

	queue_redraw();
}

void FCollider::set_debug_color(const Color& color) {
	debug_color = color;
	queue_redraw();
}

void FCollider::_notification(int p_what) {
	FComponent::_notification(p_what);

	switch (p_what) {
		case NOTIFICATION_READY: {
			listen_to_shape_change();
			queue_redraw();

			FRAGILE_RUNTIME_API;
			if (auto* pw = FPhysicsWorld::get_singleton(); pw != nullptr) {
				pw->register_collider(this);
			}
		} break;
		case NOTIFICATION_PREDELETE: {
			if (auto* pw = FPhysicsWorld::get_singleton(); pw != nullptr) {
				pw->unregister_collider(this);
			}
		} break;
	}
}

Ref<FHitResult> FCollider::hit_segment(const Vector2& from, const Vector2& to, uint32_t mask) const {
	Ref<FHitResult> res;
	if (mask & collision_layer && get_collision_mode() & COLLISION_ONLY) {
		if (const auto contact = intersects_segment(from, to); contact.has_value()) {
			res.instantiate();
			res->set_hit_collider(const_cast<FCollider*>(this));
			res->set_hit_point((*contact)[0]);
			res->set_hit_normal((*contact)[1]);
		}
	}
	return res;
}

bool FCollider::detect_aabb(const Rect2& aabb, uint32_t mask) const {
	if (mask & collision_layer && get_collision_mode() & QUERY_ONLY) {
		return intersects_aabb(aabb);
	}

	return false;
}

void FCollider::emit_actor_entered_signal(FActor* actor, bool is_entered) {
	emit_signal(is_entered ? StringName{ "on_actor_entered" } : StringName{ "on_actor_exited" }, actor);
}

std::optional<PackedVector2Array> FCollider::intersects_segment([[maybe_unused]] const Vector2& from, [[maybe_unused]] const Vector2& to) const {
	return std::nullopt;
}

bool FCollider::intersects_aabb([[maybe_unused]] const Rect2& aabb) const {
	return false;
}

}	 // namespace fragile::framework::physics
