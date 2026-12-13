#ifndef __FRAGILE_AI_CONTROLLER_H__
#define __FRAGILE_AI_CONTROLLER_H__

#include "controller.h"
#include "godot_cpp/classes/wrapped.hpp"

namespace fragile::framework {

class FAIController : public FController {
	GDCLASS(FAIController, FController);

protected:
	static void _bind_methods();

	// TODO: movement

	// TODO: focus
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_AI_CONTROLLER_H__
