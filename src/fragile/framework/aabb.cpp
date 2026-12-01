#include "fragile/framework/aabb.h"

#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"

namespace fragile::framework {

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
	FActor::_draw();

	if (const auto* tree = get_tree(); (!utils::is_in_editor() && !tree->is_debugging_collisions_hint()) || !shape.is_valid()) {
		return;
	}

	auto rect = shape->get_rect();
	rect.position += get_position();
	draw_rect(rect, debug_color, true);
}

void FAABB::_notification(int p_what) {
	FActor::_notification(p_what);

	if (p_what == NOTIFICATION_READY) {
		listen_to_shape_change();
		queue_redraw();
	}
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

}	 // namespace fragile::framework
