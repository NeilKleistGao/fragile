#ifndef __FRAGILE_PLAYER_STATE_H__
#define __FRAGILE_PLAYER_STATE_H__

#include "info.h"

namespace fragile::framework {

/**
 * @brief Per-player session state that outlives the player's pawn and level.
 *
 * Mirrors Unreal Engine's APlayerState: the data that belongs to one
 * player rather than to their character - identity, scores, stats. Like
 * every FInfo it lives outside any level.
 *
 * FLevel::spawn_player_with_controller() instantiates one from the game
 * mode's player_state_prefab and hands it to the spawned controller, which
 * adopts and parents it (FPlayerController::set_player_state).
 *
 * FPlayerState itself carries no data; derived classes add the fields the
 * game needs.
 */
class FPlayerState : public FInfo {
	GDCLASS(FPlayerState, FInfo);

protected:
	static void _bind_methods();
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_PLAYER_STATE_H__
