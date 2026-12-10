#ifndef __FRAGILE_PLAYER_STATE_H__
#define __FRAGILE_PLAYER_STATE_H__

#include "info.h"

namespace fragile::framework {

class FPlayerState : public FInfo {
	GDCLASS(FPlayerState, FInfo);

protected:
	static void _bind_methods();
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_PLAYER_STATE_H__
