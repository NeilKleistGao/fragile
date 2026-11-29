#ifndef __FRAGILE_SPAWN_POINT_H__
#define __FRAGILE_SPAWN_POINT_H__

#include "actor.h"

namespace fragile::framework {

/**
 * @brief An actor that marks where the player character starts.
 *
 * Place one in a level scene: FLevel::spawn_player_with_controller() places
 * the spawned player character at the first FSpawnPoint's position and then
 * frees the spawn point, so it only exists while authoring the level. In the
 * editor it draws a white cross at its position as a placement marker.
 */
class FSpawnPoint : public FActor {
	GDCLASS(FSpawnPoint, FActor)

protected:
	static void _bind_methods();

public:
	void _draw() override;
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_SPAWN_POINT_H__
