#include "../../../../include/fragile/framework/physics/aabb.h"

#include "fragile/framework/actor.h"
#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"

#include <godot_cpp/classes/geometry2d.hpp>

namespace fragile::framework::physics {

void FAABB::listen_to_shape_change() {
	if (const auto cb = Callable{ this, "queue_redraw" }; !shape.is_null() && shape.is_valid() && !shape->is_connected("changed", cb)) {
		shape->connect("changed", cb);
	}
}

void FAABB::_bind_methods() {
	ADD_SHAPE2D_PROPERTY(FAABB, shape, "s");
	ADD_COLOR_PROPERTY(FAABB, debug_color, "color");
}

void FAABB::_draw() {
	Node2D::_draw();

	if (const auto* tree = get_tree(); (!utils::is_in_editor() && !tree->is_debugging_collisions_hint()) || !shape.is_valid()) {
		return;
	}

	auto rect = shape->get_rect();
	rect.position += get_position();
	draw_rect(rect, debug_color, true);
}

void FAABB::_notification(int p_what) {
	Node2D::_notification(p_what);

	if (p_what == NOTIFICATION_READY) {
		listen_to_shape_change();
		queue_redraw();
	}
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

bool FAABB::contains(const Vector2& point) const {
	if (!shape.is_null() && shape.is_valid()) {
		const auto& rect = get_sensor_points();
		return Geometry2D::get_singleton()->is_point_in_polygon(point, rect);
	}
	return false;
}

bool FAABB::intersects_segment(const Vector2& from, const Vector2& to, Vector2* r_point) const {
	if (!shape.is_null() && shape.is_valid()) {
		const auto& rect = get_sensor_points();
		for (int i = 0; i < rect.size(); ++i) {
			if (const Variant hit = Geometry2D::get_singleton()->segment_intersects_segment(from, to, rect[i], rect[(i + 1) % rect.size()]); hit.get_type() != Variant::NIL) {
				if (r_point != nullptr) {
					Vector2 pos = hit;
					*r_point = pos;
				}
				return true;
			}
		}
	}
	return false;
}

void FAABB::set_shape(const Ref<Shape2D>& s) {
	if (s.is_null() || (s.is_valid() && s->is_class(StringName{ "RectangleShape2D" }))) {
		if (!shape.is_null() && shape.is_valid()) {
			shape->disconnect("changed", Callable{ this, "queue_redraw" });
		}
		shape = s;
		listen_to_shape_change();
	}
	else {
		print_error("AABB can only maintain RectangleShape2D shape.");
	}

	queue_redraw();
}

void FAABB::set_debug_color(const Color& color) {
	debug_color = color;
	queue_redraw();
}

}	 // namespace fragile::framework::physics
