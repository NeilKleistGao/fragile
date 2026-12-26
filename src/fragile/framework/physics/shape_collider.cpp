#include "fragile/framework/physics/shape_collider.h"

#include "fragile/utils/register_helper.h"

namespace fragile::framework::physics {

void FShapeCollider::_bind_methods() {
	ADD_SHAPE2D_PROPERTY(FShapeCollider, shape, "s");
	ADD_COLOR_PROPERTY(FShapeCollider, debug_color, "color");

	ADD_SIGNAL(MethodInfo("on_actor_entered", PropertyInfo(Variant::OBJECT, "actor", PROPERTY_HINT_NODE_TYPE, "FActor", PROPERTY_USAGE_DEFAULT, "FActor")));
	ADD_SIGNAL(MethodInfo("on_actor_exited", PropertyInfo(Variant::OBJECT, "actor", PROPERTY_HINT_NODE_TYPE, "FActor", PROPERTY_USAGE_DEFAULT, "FActor")));
	ADD_SIGNAL(MethodInfo("actor_collision_begun", PropertyInfo(Variant::OBJECT, "actor", PROPERTY_HINT_NODE_TYPE, "FActor", PROPERTY_USAGE_DEFAULT, "FActor")));
	ADD_SIGNAL(MethodInfo("actor_collision_ended", PropertyInfo(Variant::OBJECT, "actor", PROPERTY_HINT_NODE_TYPE, "FActor", PROPERTY_USAGE_DEFAULT, "FActor")));
}

StringName FShapeCollider::get_shape_class_name() const {
	return "";
}

void FShapeCollider::listen_to_shape_change() {
	if (const auto cb = Callable{ this, "queue_redraw" }; !shape.is_null() && shape.is_valid() && !shape->is_connected("changed", cb)) {
		shape->connect("changed", cb);
	}
}

void FShapeCollider::set_shape(const Ref<Shape2D>& s) {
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

void FShapeCollider::set_debug_color(const Color& color) {
	debug_color = color;
	queue_redraw();
}

void FShapeCollider::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_READY: {
			listen_to_shape_change();
			queue_redraw();
		} break;
	}
}

TypedArray<FHitResult> FShapeCollider::hit_segment(const Vector2& from, const Vector2& to, uint32_t mask) const {
	TypedArray<FHitResult> results;
	if ((mask & get_collision_layer()) && (get_collision_mode() & COLLISION_ONLY)) {
		if (const auto contact = intersects_segment(from, to); contact.has_value()) {
			Ref<FHitResult> res;
			res.instantiate();
			res->set_hit_collider(const_cast<FShapeCollider*>(this));
			res->set_hit_point((*contact)[0]);
			res->set_hit_normal((*contact)[1]);
			results.push_back(res);
		}
	}
	return results;
}

TypedArray<FHitResult> FShapeCollider::sweep_aabb(const Rect2& aabb, const Vector2& delta, uint32_t mask) const {
	TypedArray<FHitResult> results;
	if ((mask & get_collision_layer()) && (get_collision_mode() & COLLISION_ONLY)) {
		if (const auto contact = sweep_aabb_shape(aabb, delta); contact.has_value()) {
			Ref<FHitResult> res;
			res.instantiate();
			res->set_hit_collider(const_cast<FShapeCollider*>(this));
			res->set_hit_point((*contact)[0]);
			res->set_hit_normal((*contact)[1]);
			results.push_back(res);
		}
	}
	return results;
}

Vector<OverlapResult> FShapeCollider::detect_aabb(const Rect2& aabb, uint32_t mask) const {
	Vector<OverlapResult> results;
	if ((mask & get_collision_layer()) && (get_collision_mode() & QUERY_ONLY) && intersects_aabb(aabb)) {
		results.push_back(OverlapResult{ const_cast<FShapeCollider*>(this), nullptr });
	}
	return results;
}

void FShapeCollider::emit_actor_entered_signal(FActor* actor, bool is_entered, [[maybe_unused]] TileMapLayer* layer) {
	emit_signal(is_entered ? StringName{ "on_actor_entered" } : StringName{ "on_actor_exited" }, actor);
}

void FShapeCollider::emit_actor_collision_signal(FActor* actor, bool is_begun, [[maybe_unused]] TileMapLayer* layer) {
	emit_signal(is_begun ? StringName{ "actor_collision_begun" } : StringName{ "actor_collision_ended" }, actor);
}

std::optional<PackedVector2Array> FShapeCollider::intersects_segment([[maybe_unused]] const Vector2& from, [[maybe_unused]] const Vector2& to) const {
	return std::nullopt;
}

std::optional<PackedVector2Array> FShapeCollider::sweep_aabb_shape([[maybe_unused]] const Rect2& aabb, [[maybe_unused]] const Vector2& delta) const {
	return std::nullopt;
}

bool FShapeCollider::intersects_aabb([[maybe_unused]] const Rect2& aabb) const {
	return false;
}

}	 // namespace fragile::framework::physics
