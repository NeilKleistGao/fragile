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

void FCollider::_draw() {
	if (const auto* tree = get_tree(); (!utils::is_in_editor() && !tree->is_debugging_collisions_hint()) || !shape.is_valid()) {
		return;
	}

	auto rect = shape->get_rect();
	rect.position += get_position();
	draw_rect(rect, debug_color, true);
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

Ref<FHitResult> FCollider::hit_point(const Vector2& point, uint32_t mask) const {
	Ref<FHitResult> res;
	if (mask & collision_layer && contains(point)) {
		res.instantiate();
		res->set_hit_actor(get_actor());
		res->set_hit_point(point);
	}
	return res;
}

Ref<FHitResult> FCollider::hit_segment(const Vector2& from, const Vector2& to, uint32_t mask) const {
	Ref<FHitResult> res;
	if (mask & collision_layer) {
		Vector2 point;	// TODO: set normal?
		if (intersects_segment(from, to, &point)) {
			res.instantiate();
			res->set_hit_actor(get_actor());
			res->set_hit_point(point);
		}
	}
	return res;
}

bool FCollider::contains([[maybe_unused]] const Vector2& point) const {
	return false;
}

bool FCollider::intersects_segment([[maybe_unused]] const Vector2& from, [[maybe_unused]] const Vector2& to, [[maybe_unused]] Vector2* point) const {
	return false;
}

}	 // namespace fragile::framework::physics
