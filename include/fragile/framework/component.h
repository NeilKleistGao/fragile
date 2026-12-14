#ifndef __FRAGILE_COMPONENT_H__
#define __FRAGILE_COMPONENT_H__

#include "../global.h"

#include <godot_cpp/classes/node2d.hpp>

namespace fragile::framework {
class FActor;

class FComponent : public Node2D {
	GDCLASS(FComponent, Node2D);

protected:
	static void _bind_methods();

public:
	[[nodiscard]] FActor* get_actor() const;
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_COMPONENT_H__
