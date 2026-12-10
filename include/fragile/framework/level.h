#ifndef __FRAGILE_FRAMEWORK_LEVEL_H__
#define __FRAGILE_FRAMEWORK_LEVEL_H__

#include "player_controller.h"
#include "spawn_point.h"

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/packed_scene.hpp>
#include <godot_cpp/variant/array.hpp>

namespace fragile::framework {

class FActor;
class FCharacter;
class FController;
class FGameMode;

/**
 * @brief A container of actors.
 *
 * Mirrors Unreal Engine's ULevel: it holds the actors that make up one part
 * of the game world. Levels are created and opened at runtime through
 * FWorld::open_level.
 *
 * A level also spawns and owns its game mode: at ready it instantiates
 * override_game_mode when set, or else the current world's game_mode_prefab,
 * then spawns the player character, controller and player state described
 * by that game mode. At runtime every FActor child of this level is
 * registered as an actor at ready, and the spawned player character is
 * registered when it
 * spawns; the game mode and the controller are plain FInfo nodes and stay
 * unregistered.
 */
class FLevel : public Node2D {
	GDCLASS(FLevel, Node2D)

private:
	/**
	 * @brief Actors registered through add_actor(), in insertion order.
	 *
	 * Holds raw FActor pointers; an entry is not removed automatically when
	 * its actor is freed, so readers must skip invalid entries (hit_first()
	 * does).
	 */
	Array actors;

	/**
	 * @brief Scene whose root derives from FGameMode, overriding the world default.
	 *
	 * Assigned through the @c override_game_mode property and validated by
	 * set_override_game_mode(). When unset, ready falls back to the
	 * current world's FWorld::get_game_mode_prefab().
	 */
	Ref<PackedScene> override_game_mode;

	/**
	 * @brief Game mode spawned for this level; @c nullptr when none is set.
	 *
	 * Created at ready by spawn_game_mode() and added as a child node of
	 * this level. Freed together with the level.
	 */
	FGameMode* game_mode{ nullptr };

	/**
	 * @brief Character spawned for the local player; @c nullptr when none.
	 *
	 * Created at ready from the game mode's character prefab.
	 */
	FCharacter* player{ nullptr };

	/**
	 * @brief Controller spawned for the local player; @c nullptr when none.
	 *
	 * Created at ready from the game mode's controller prefab; takes
	 * control of @c player.
	 */
	FPlayerController* controller{ nullptr };

	/**
	 * @brief Spawns this level's game mode and adds it as a child node.
	 *
	 * Uses override_game_mode when it is set, otherwise the current world's
	 * game_mode_prefab. Prints an error and leaves game_mode @c nullptr when
	 * no usable prefab is available.
	 */
	void spawn_game_mode();

	/**
	 * @brief Spawns the player character, controller and player state and binds them.
	 *
	 * The prefabs are read from game_mode, whose state is not checked here:
	 * the caller must ensure game_mode is not @c nullptr. A character or
	 * controller prefab that is unset or cannot be instantiated simply
	 * spawns nothing for that side, without printing an error; a controller
	 * without a usable player state reports an error.
	 *
	 * Each spawned node is added as a child of this level; the character is
	 * additionally registered as an actor (add_actor()), and the spawn point
	 * it consumed is unregistered with remove_actor() and then freed by the
	 * caller. The controller takes control of the character once both exist
	 * and adopts the player state (FPlayerController::set_player_state).
	 */
	void spawn_player_with_controller();

	/**
	 * @brief Returns the first FSpawnPoint child of this level.
	 *
	 * Used by spawn_player_with_controller(): the player character starts at
	 * the spawn point's position and the point is then unregistered with
	 * remove_actor() and freed by the caller.
	 *
	 * @return The spawn point, or @c nullptr when the level has none.
	 */
	[[nodiscard]] FSpawnPoint* load_spawn_point() const;

	/**
	 * @brief Unregisters @p actor and removes it from the tree without freeing it.
	 *
	 * Used when a registered actor is about to be freed (the spawn point
	 * consumed while spawning the player), so the list does not keep a
	 * dangling entry. The caller frees the actor afterwards.
	 *
	 * @param actor Actor to remove; @c nullptr and unregistered actors are ignored.
	 */
	void remove_actor(FActor* actor);

protected:
	static void _bind_methods();

public:
	/**
	 * @brief Registers @p actor and adds it as a child node.
	 *
	 * Does nothing when @p actor is @c nullptr. A name already used by a
	 * registered actor - including registering the same actor twice - is
	 * refused with an error and nothing is added. An actor that already has
	 * a parent is registered without being re-parented.
	 *
	 * @param actor Actor to attach to this level; @c nullptr is ignored.
	 */
	void add_actor(FActor* actor);

	/**
	 * @brief Sets the scene used as this level's game mode.
	 *
	 * The scene's root node must derive from FGameMode (checked with
	 * fragile::utils::is_scene_root_derived_from); anything else is refused
	 * with an error and the previous prefab is kept. Passing @c nullptr
	 * removes the override so the world's game_mode_prefab is used again.
	 *
	 * @param prefab Scene whose root is an FGameMode subclass, or @c nullptr.
	 */
	void set_override_game_mode(const Ref<PackedScene>& prefab);

	/**
	 * @brief Returns the scene used as this level's game mode override.
	 *
	 * @return The assigned PackedScene, or @c nullptr when no override is set.
	 */
	[[nodiscard]] Ref<PackedScene> get_override_game_mode() const;

	// Handles the ready-time actor registration and spawning, and clears the
	// pointers to the spawned nodes when the level is torn down.
	void _notification(int p_what);

	/**
	 * @brief Returns the character spawned for the local player.
	 *
	 * @return The player character, or @c nullptr when none was spawned.
	 */
	[[nodiscard]] FCharacter* get_player_character() const;

	/**
	 * @brief Returns the controller spawned for the local player.
	 *
	 * @return The player controller, or @c nullptr when none was spawned.
	 */
	[[nodiscard]] FController* get_player_controller() const;

	/**
	 * @brief Returns the first collidable actor hit by a point query.
	 *
	 * Walks the registered actors in insertion order and asks each actor
	 * whose can_be_collided() is true for hit_point(); the first hit wins.
	 * Freed actors still listed are skipped. Actors outside the screen are
	 * not culled yet.
	 *
	 * @param point Global-space point to test.
	 * @param mask Collision layers the query is interested in.
	 * @return The first hit result, or an empty Ref when no actor is hit.
	 */
	[[nodiscard]] Ref<physics::FHitResult> hit_first(const Vector2& point, uint32_t mask) const;

	/**
	 * @brief Returns the first collidable actor hit by a segment query.
	 *
	 * The segment counterpart of the point overload above: walks the
	 * registered actors in insertion order and asks each actor whose
	 * can_be_collided() is true for hit_segment(); the first hit wins.
	 * Freed actors still listed are skipped. Actors outside the screen are
	 * not culled yet.
	 *
	 * @param from Global-space start of the segment.
	 * @param to Global-space end of the segment.
	 * @param mask Collision layers the query is interested in.
	 * @return The first hit result, or an empty Ref when no actor is hit.
	 */
	[[nodiscard]] Ref<physics::FHitResult> hit_first(const Vector2& from, const Vector2& to, uint32_t mask) const;
	// TODO: overload
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_FRAMEWORK_LEVEL_H__
