#ifndef __FRAGILE_AI_CONTROLLER_H__
#define __FRAGILE_AI_CONTROLLER_H__

#include "controller.h"

#include <godot_cpp/classes/navigation_agent2d.hpp>
#include <godot_cpp/classes/wrapped.hpp>

namespace fragile::framework {

class FAIController : public FController {
	GDCLASS(FAIController, FController);

private:
	NavigationAgent2D* navi_agent{ nullptr };

protected:
	static void _bind_methods();

public:
	void _notification(int p_what);

	// TODO: movement

	// TODO: focus
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_AI_CONTROLLER_H__
