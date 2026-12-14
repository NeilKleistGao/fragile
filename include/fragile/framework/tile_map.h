#ifndef __FRAGILE_TILE_MAP_H__
#define __FRAGILE_TILE_MAP_H__

#include "actor.h"
#include "godot_cpp/classes/tile_data.hpp"
#include "physics/hit_result.h"
#include "physics/tile_collider.h"

namespace fragile::framework {

/**
 * @brief Actor that groups TileMapLayer children into one tile map.
 *
 * A thin container rather than a reimplementation of Godot's tile map: the
 * map itself lives in TileMapLayer children, while this actor only enforces
 * that rule. Any other child type is reported with an error at ready and on
 * child-order changes, and surfaces as a configuration warning in the
 * editor.
 */
class FTileMap : public FActor {
	GDCLASS(FTileMap, FActor)

private:
	/**
	 * @brief Logs an error for every child that is not a TileMapLayer.
	 *
	 * Called at ready and whenever the child order changes.
	 */
	void validate_children() const;

	/**
	 * @brief Whether Y-sorting is enabled on this map and every layer child.
	 *
	 * Assigned through the @c enable_y_sorting_recursively property and
	 * applied to this actor and all TileMapLayer children by
	 * set_enable_y_sorting_recursively().
	 */
	bool enable_y_sorting_recursively{ false };

protected:
	static void _bind_methods();

public:
	void _notification(int p_what);

	[[nodiscard]] PackedStringArray _get_configuration_warnings() const override;

	/**
	 * @brief Enables or disables Y-sorting on this map and all its layers.
	 *
	 * Sets the flag on this actor and on every TileMapLayer child so tiles
	 * and actors overlap correctly by their Y position.
	 *
	 * @param flag @c true to enable Y-sorting recursively.
	 */
	void set_enable_y_sorting_recursively(bool flag);
	/** @brief Returns whether Y-sorting is enabled on this map and all its layers. */
	[[nodiscard]] bool get_enable_y_sorting_recursively() const { return enable_y_sorting_recursively; }
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_TILE_MAP_H__
