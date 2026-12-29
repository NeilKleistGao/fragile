#ifndef __FRAGILE_ROOM_H__
#define __FRAGILE_ROOM_H__

#include "fragile/framework/actor.h"
#include "fragile/interface/container.h"
#include "fragile/interface/interfaces.h"
#include "fragile/utils/register_helper.h"

namespace fragile::framework {

class FRoom : public FActor, IMPLEMENTS(IContainer) {
	GDCLASS(FRoom, FActor);

protected:
	static void _bind_methods();

public:
	FORWARD_PROPERTY_FROM(IContainer, Ref<Shape2D>, shape);
	FORWARD_PROPERTY_FROM(IContainer, Color, debug_color);

	void _draw() override;
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_ROOM_H__
