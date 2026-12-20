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
	ADD_SIGNAL(MethodInfo("actor_collision_begun", PropertyInfo(Variant::OBJECT, "actor", PROPERTY_HINT_NODE_TYPE, "FActor", PROPERTY_USAGE_DEFAULT, "FActor")));
	ADD_SIGNAL(MethodInfo("actor_collision_ended", PropertyInfo(Variant::OBJECT, "actor", PROPERTY_HINT_NODE_TYPE, "FActor", PROPERTY_USAGE_DEFAULT, "FActor")));
}

void FCollider::begin_collision_step() {
	for (const auto& p : colliding_colliders) {
		colliding_colliders[p.key] += 1;
	}
}

void FCollider::record_collisions(FActor* actor, const TypedArray<FCollider>& contacts) {
	for (const auto& contact : contacts) {
		if (auto* collider = cast_to<FCollider>(contact); collider != nullptr) {
			const uint64_t id = collider->get_instance_id();
			if (!colliding_colliders.has(id)) {
				colliding_colliders.insert(id, 0);
				collider->emit_actor_collision_signal(actor, true);
			}
			else {
				colliding_colliders[id] = 0;
			}
		}
	}
}

void FCollider::try_end_collisions(FActor* actor) {
	TypedArray<uint64_t> dead_index{};
	for (const auto& p : colliding_colliders) {
		// A zero-length sweep after velocity projection does not mean contact ended.
		if (p.value > 1) {
			if (auto* collider = cast_to<FCollider>(ObjectDB::get_instance(p.key)); collider != nullptr && collider->is_inside_tree()) {
				collider->emit_actor_collision_signal(actor, false);
			}

			dead_index.push_back(p.key);
		}
	}

	for (const uint64_t id : dead_index) {
		colliding_colliders.erase(id);
	}
}

void FCollider::try_enter_areas(FActor* actor, const Rect2& rect) {
	for (const auto& p : entered_areas) {
		entered_areas[p.key] = false;
	}

	const auto areas = FPhysicsWorld::get_singleton()->detect_all(rect, collision_mask);
	for (const auto& node : areas) {
		if (auto* collider = cast_to<FCollider>(node); collider != nullptr) {
			if (!entered_areas.has(collider->get_instance_id())) {
				entered_areas.insert(collider->get_instance_id(), true);
				collider->emit_actor_entered_signal(actor, true);
			}
			else {
				entered_areas[collider->get_instance_id()] = true;
			}
		}
	}

	TypedArray<uint64_t> dead_index{};
	for (const auto& p : entered_areas) {
		if (!p.value) {
			if (auto* area = cast_to<FCollider>(ObjectDB::get_instance(p.key)); area != nullptr && area->is_inside_tree()) {
				area->emit_actor_entered_signal(actor, false);
			}

			dead_index.push_back(p.key);
		}
	}

	for (const uint64_t id : dead_index) {
		entered_areas.erase(id);
	}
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
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			FRAGILE_RUNTIME_API;
			if (auto* pw = FPhysicsWorld::get_singleton(); pw != nullptr) {
				pw->register_collider(*this);
			}
		} break;
		case NOTIFICATION_READY: {
			listen_to_shape_change();
			queue_redraw();
		} break;
		case NOTIFICATION_EXIT_TREE: {
			entered_areas.clear();
			colliding_colliders.clear();

			FRAGILE_RUNTIME_API;
			if (auto* pw = FPhysicsWorld::get_singleton(); pw != nullptr) {
				pw->unregister_collider(*this);
			}
		} break;
		case NOTIFICATION_PREDELETE: {
			if (auto* pw = FPhysicsWorld::get_singleton(); pw != nullptr) {
				pw->unregister_collider(*this);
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

void FCollider::emit_actor_collision_signal(FActor* actor, bool is_begun) {
	emit_signal(is_begun ? StringName{ "actor_collision_begun" } : StringName{ "actor_collision_ended" }, actor);
}

std::optional<PackedVector2Array> FCollider::intersects_segment([[maybe_unused]] const Vector2& from, [[maybe_unused]] const Vector2& to) const {
	return std::nullopt;
}

bool FCollider::intersects_aabb([[maybe_unused]] const Rect2& aabb) const {
	return false;
}

}	 // namespace fragile::framework::physics
