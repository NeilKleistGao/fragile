#ifndef __FRAGILE_CONTAINER_H__
#define __FRAGILE_CONTAINER_H__

#include "fragile/interface/shape.h"
#include "fragile/utils/editor.h"

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/vector2.hpp>

namespace fragile::interface {

class IContainer : public IShape {
protected:
	[[nodiscard]] StringName get_shape_class_name() const final { return "RectangleShape2D"; }

	[[nodiscard]] Rect2 get_room_rect() const {
		if (!shape.is_valid()) {
			return Rect2{};
		}

		auto rect = shape->get_rect();
		const auto extent = rect.size / 2;
		rect.position += extent;
		return rect;
	}

	void draw_container() {
		auto* node = dynamic_cast<Node2D*>(this);
		if (node == nullptr || !shape.is_valid()) {
			return;
		}

		if (const auto* tree = node->get_tree(); tree == nullptr || (!utils::is_in_editor() && !tree->is_debugging_collisions_hint())) {
			return;
		}

		node->draw_rect(get_room_rect(), debug_color, true);
	}

public:
	[[nodiscard]] bool contains_point(const Vector2& global_pos) const {
		if (!shape.is_valid()) {
			return false;
		}

		const auto* node = dynamic_cast<const Node2D*>(this);
		if (node == nullptr) {
			return false;
		}

		return get_room_rect().has_point(node->to_local(global_pos));
	}
};

}	 // namespace fragile::interface

#endif	// __FRAGILE_CONTAINER_H__
