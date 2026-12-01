#ifndef __FRAGILE_AABB_H__
#define __FRAGILE_AABB_H__

#include "actor.h"

namespace fragile::framework {

class FAABB : public FActor {
	GDCLASS(FAABB, FActor)
protected:
	static void _bind_methods();
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_AABB_H__
