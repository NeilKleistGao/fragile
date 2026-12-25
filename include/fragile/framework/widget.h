#ifndef __FRAGILE_WIDGET_H__
#define __FRAGILE_WIDGET_H__

#include "fragile/global.h"

#include <godot_cpp/classes/control.hpp>

namespace fragile::framework {

class FWidget : public Control {
	GDCLASS(FWidget, Control);

protected:
	static void _bind_methods();
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_WIDGET_H__
