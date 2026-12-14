#ifndef __FRAGILE_COLLIDER_H__
#define __FRAGILE_COLLIDER_H__

#include "../component.h"

namespace fragile::framework::physics {

class FCollider : public FComponent {
	GDCLASS(FCollider, FComponent);

protected:
	static void _bind_methods();
};

}	 // namespace fragile::framework::physics

#endif	// __FRAGILE_COLLIDER_H__
