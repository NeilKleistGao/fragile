#ifndef __FRAGILE_SHAPE_H__
#define __FRAGILE_SHAPE_H__

#include "../global.h"

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/shape2d.hpp>

namespace fragile::interface {

class IShape {
protected:
	void listen_to_shape_change() {
		if (const auto cb = Callable{ dynamic_cast<Object*>(this), "queue_redraw" }; !shape.is_null() && shape.is_valid() && !shape->is_connected("changed", cb)) {
			shape->connect("changed", cb);
		}
	}

	Ref<Shape2D> shape;

	Color debug_color{ 1.0f, 1.0f, 1.0f, 0.25f };

	[[nodiscard]] virtual StringName get_shape_class_name() const { return ""; }

public:
	void set_shape(const Ref<Shape2D>& s) {
		if (s.is_null() || (s.is_valid() && s->is_class(get_shape_class_name()))) {
			if (!shape.is_null() && shape.is_valid()) {
				shape->disconnect("changed", Callable{ dynamic_cast<Object*>(this), "queue_redraw" });
			}
			shape = s;
			listen_to_shape_change();
		}
		else {
			print_error(String{ "Only " } + get_shape_class_name() + String{ " is acceptable." });
		}

		dynamic_cast<Node2D*>(this)->queue_redraw();
	}

	[[nodiscard]] Ref<Shape2D> get_shape() const { return shape; }

	void set_debug_color(const Color& color) {
		debug_color = color;
		dynamic_cast<Node2D*>(this)->queue_redraw();
	}

	[[nodiscard]] Color get_debug_color() const { return debug_color; }
};

}	 // namespace fragile::interface

#endif	// __FRAGILE_SHAPE_H__
