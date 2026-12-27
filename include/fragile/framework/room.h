#ifndef __FRAGILE_ROOM_H__
#define __FRAGILE_ROOM_H__

#include "fragile/framework/actor.h"
#include "fragile/interface/interfaces.h"
#include "fragile/interface/shape.h"
#include "fragile/utils/register_helper.h"

namespace fragile::framework {

class FRoom : public FActor, IMPLEMENTS(IShape) {
	GDCLASS(FRoom, FActor);

private:
	Rect2 get_room_rect() const;

protected:
	static void _bind_methods();

	[[nodiscard]] StringName get_shape_class_name() const override;

public:
	FORWARD_PROPERTY_FROM(IShape, Ref<Shape2D>, shape);
	FORWARD_PROPERTY_FROM(IShape, Color, debug_color);

	void _draw() override;
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_ROOM_H__
