#ifndef __FRAGILE_AABB_H__
#define __FRAGILE_AABB_H__

#include "actor.h"

#include <godot_cpp/classes/shape2d.hpp>

namespace fragile::framework {

class FAABB : public FActor {
	GDCLASS(FAABB, FActor);

private:
	Ref<Shape2D> shape;
	Color debug_color{ 1.0f, 1.0f, 1.0f, 0.25f };

	void listen_to_shape_change();

protected:
	static void _bind_methods();

public:
	void set_shape(const Ref<Shape2D>& s);
	[[nodiscard]] Ref<Shape2D> get_shape() const { return shape; }

	void set_debug_color(const Color& color);
	[[nodiscard]] Color get_debug_color() const { return debug_color; }

	void _draw() override;

	void _notification(int p_what);
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_AABB_H__
