#ifndef __FRAGILE_ROOM_H__
#define __FRAGILE_ROOM_H__

#include "actor.h"
#include "fragile/framework/actor.h"

namespace fragile::framework {

class FRoom : public FActor {
	GDCLASS(FRoom, FActor);

protected:
	static void _bind_methods();
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_ROOM_H__
