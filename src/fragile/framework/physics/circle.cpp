#include "fragile/framework/physics/circle.h"

#include "fragile/utils/editor.h"

#include <godot_cpp/classes/circle_shape2d.hpp>
#include <godot_cpp/classes/geometry2d.hpp>

namespace fragile::framework::physics {

void FCircle::_bind_methods() {
}

StringName FCircle::get_shape_class_name() const {
	return "CircleShape2D";
}

std::optional<PackedVector2Array> FCircle::intersects_segment(const Vector2& from, const Vector2& to) const {
	if (!shape.is_null() && shape.is_valid()) {
		const auto* circle = cast_to<CircleShape2D>(shape.ptr());
		const auto center = get_global_position();
		if (const Variant result = Geometry2D::get_singleton()->segment_intersects_circle(from, to, center, circle->get_radius());
						result.get_type() == Variant::FLOAT) {
			// segment_intersects_circle returns the position on the segment as a
			// number in [0, 1], or -1.0 when the segment misses the circle.
			if (const real_t t = result; t >= 0.0) {
				const auto hit_point = from + (to - from) * t;
				return PackedVector2Array{ hit_point, (hit_point - center).normalized() };
			}
		}
	}
	return std::nullopt;
}

bool FCircle::intersects_aabb(const Rect2& aabb) const {
	const auto& center = get_global_position();
	const auto& closest = center.clamp(aabb.position, aabb.position + aabb.size);
	const auto* circle = cast_to<CircleShape2D>(shape.ptr());
	return closest.distance_squared_to(center) < circle->get_radius() * circle->get_radius();
}

void FCircle::_draw() {
	if (const auto* tree = get_tree(); (!utils::is_in_editor() && !tree->is_debugging_collisions_hint()) || !shape.is_valid()) {
		return;
	}

	const auto* circle = cast_to<CircleShape2D>(shape.ptr());
	draw_circle(get_position(), circle->get_radius(), debug_color);
}

}	 // namespace fragile::framework::physics
