#ifndef __FRAGILE_TILE_MAP_H__
#define __FRAGILE_TILE_MAP_H__

#include "actor.h"
#include "godot_cpp/classes/tile_data.hpp"
#include "physics/hit_result.h"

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

	bool enable_y_sorting_recursively{ false };

	static uint32_t get_tile_collision_layer(const Ref<TileSet>& set, const TileData* data);

	// TODO: layer filter

protected:
	static void _bind_methods();

public:
	void _notification(int p_what);

	PackedStringArray _get_configuration_warnings() const override;

	void set_enable_y_sorting_recursively(bool flag);
	[[nodiscard]] bool get_enable_y_sorting_recursively() const { return enable_y_sorting_recursively; }

	Ref<physics::FHitResult> hit_point(const Vector2& point, uint32_t mask) override;

	bool can_be_collided() override;
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_TILE_MAP_H__
