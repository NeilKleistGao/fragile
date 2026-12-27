#include "fragile/framework/physics/circle.h"

#include "fragile/utils/editor.h"

#include <godot_cpp/classes/circle_shape2d.hpp>

namespace fragile::framework::physics {

FCircle::FCircle() {
	set_collision_mode(QUERY_ONLY);
}

void FCircle::_bind_methods() {
}

StringName FCircle::get_shape_class_name() const {
	return "CircleShape2D";
}

bool FCircle::intersects_aabb(const Rect2& aabb) const {
	if (shape.is_null() || !shape.is_valid()) {
		return false;
	}
	const auto* circle = cast_to<CircleShape2D>(shape.ptr());
	if (circle == nullptr) {
		return false;
	}
	const auto& center = get_global_position();
	const auto& closest = center.clamp(aabb.position, aabb.position + aabb.size);
	return closest.distance_squared_to(center) < circle->get_radius() * circle->get_radius();
}

void FCircle::_draw() {
	if (const auto* tree = get_tree(); (!utils::is_in_editor() && !tree->is_debugging_collisions_hint()) || !shape.is_valid()) {
		return;
	}

	const auto* circle = cast_to<CircleShape2D>(shape.ptr());
	if (circle == nullptr) {
		return;
	}
	draw_circle(Vector2{}, circle->get_radius(), debug_color);
}

}	 // namespace fragile::framework::physics
