#include "fragile/framework/room.h"

#include "fragile/utils/editor.h"

namespace fragile::framework {

Rect2 FRoom::get_room_rect() const {
	if (!shape.is_valid()) {
		return Rect2{};
	}

	auto rect = shape->get_rect();
	const auto extent = rect.size / 2;
	rect.position += extent;
	return rect;
}

void FRoom::_bind_methods() {
	ADD_SHAPE2D_PROPERTY(FRoom, shape, "s");
	ADD_COLOR_PROPERTY(FRoom, debug_color, "color");
}

StringName FRoom::get_shape_class_name() const {
	return "RectangleShape2D";
}

void FRoom::_draw() {
	if (const auto* tree = get_tree(); (!utils::is_in_editor() && !tree->is_debugging_collisions_hint()) || !shape.is_valid()) {
		return;
	}

	draw_rect(get_room_rect(), debug_color, true);
}

}	 // namespace fragile::framework
