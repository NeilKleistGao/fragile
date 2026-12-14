#include "../../../../include/fragile/framework/physics/aabb.h"

#include "fragile/framework/actor.h"
#include "fragile/utils/editor.h"

#include <godot_cpp/classes/geometry2d.hpp>

namespace fragile::framework::physics {

void FAABB::_bind_methods() {
}

StringName FAABB::get_shape_class_name() const {
	return "RectangleShape2D";
}

PackedVector2Array FAABB::get_sensor_points() const {
	if (const auto* parent = cast_to<FActor>(get_parent()); parent != nullptr) {
		return get_sensor_points(parent->get_global_position());
	}

	return {};
}

PackedVector2Array FAABB::get_sensor_points(const Vector2& global_pos) const {
	PackedVector2Array result;
	if (!shape.is_null() && shape.is_valid()) {
		const auto& rect = shape->get_rect();
		const auto& pos = rect.position + global_pos;
		const auto& size = rect.size;
		result.append(Vector2{ pos.x, pos.y });
		result.append(Vector2{ pos.x + size.x, pos.y });
		result.append(Vector2{ pos.x + size.x, pos.y + size.y });
		result.append(Vector2{ pos.x, pos.y + size.y });
	}
	return result;
}
void FAABB::_draw() {
	if (const auto* tree = get_tree(); (!utils::is_in_editor() && !tree->is_debugging_collisions_hint()) || !shape.is_valid()) {
		return;
	}

	auto rect = shape->get_rect();
	rect.position += get_position();
	draw_rect(rect, debug_color, true);
}

bool FAABB::contains(const Vector2& point) const {
	if (!shape.is_null() && shape.is_valid()) {
		const auto& rect = get_sensor_points();
		return Geometry2D::get_singleton()->is_point_in_polygon(point, rect);
	}
	return false;
}

bool FAABB::intersects_segment(const Vector2& from, const Vector2& to, Vector2* point) const {
	if (!shape.is_null() && shape.is_valid()) {
		const auto& rect = get_sensor_points();
		for (int i = 0; i < rect.size(); ++i) {
			if (const Variant hit = Geometry2D::get_singleton()->segment_intersects_segment(from, to, rect[i], rect[(i + 1) % rect.size()]); hit.get_type() != Variant::NIL) {
				if (point != nullptr) {
					*point = hit;
				}
				return true;
			}
		}
	}
	return false;
}

}	 // namespace fragile::framework::physics
