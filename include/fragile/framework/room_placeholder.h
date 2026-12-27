#ifndef __FRAGILE_ROOM_PLACEHOLDER_H__
#define __FRAGILE_ROOM_PLACEHOLDER_H__

#include "fragile/framework/actor.h"

namespace fragile::framework {

class FRoomPlaceholder : public FActor {
	GDCLASS(FRoomPlaceholder, FActor);

protected:
	static void _bind_methods();
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_ROOM_PLACEHOLDER_H__
