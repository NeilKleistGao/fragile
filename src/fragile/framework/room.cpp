#include "fragile/framework/room.h"

namespace fragile::framework {

void FRoom::_bind_methods() {
	ADD_SHAPE2D_PROPERTY(FRoom, shape, "s");
	ADD_COLOR_PROPERTY(FRoom, debug_color, "color");
}

void FRoom::_draw() {
	draw_container();
}

}	 // namespace fragile::framework
