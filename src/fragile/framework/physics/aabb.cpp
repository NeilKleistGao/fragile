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
	return get_sensor_points(get_global_position());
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

Rect2 FAABB::get_rect() const {
	if (shape.is_null() || !shape.is_valid()) {
		return {};
	}

	auto rect = shape->get_rect();
	rect.position += get_global_position();
	return rect;
}

std::optional<PackedVector2Array> FAABB::intersects_segment(const Vector2& from, const Vector2& to) const {
	if (shape.is_null() || !shape.is_valid()) {
		return std::nullopt;
	}

	const auto& rect = get_sensor_points();
	bool found = false;
	float closest = 0.0f;
	Vector2 closest_point;
	Vector2 closest_normal;
	const auto direction = to - from;
	for (int i = 0; i < rect.size(); ++i) {
		const auto edge_start = rect[i];
		const auto edge_end = rect[(i + 1) % rect.size()];
		if (const auto hit = Geometry2D::get_singleton()->segment_intersects_segment(from, to, edge_start, edge_end); hit.get_type() != Variant::NIL) {
			const Vector2 candidate = hit;
			const float distance = (candidate - from).length_squared();
			if (const auto candidate_normal = (edge_end - edge_start).orthogonal().normalized(); !found || distance < closest || (Math::is_equal_approx(distance, closest) && candidate_normal.dot(direction) < closest_normal.dot(direction))) {
				found = true;
				closest = distance;
				closest_point = candidate;
				closest_normal = candidate_normal;
			}
		}
	}

	if (!found) {
		return std::nullopt;
	}
	return PackedVector2Array{ closest_point, closest_normal };
}
bool FAABB::intersects_aabb(const Rect2& aabb) const {
	return get_rect().intersects(aabb);
}

}	 // namespace fragile::framework::physics
