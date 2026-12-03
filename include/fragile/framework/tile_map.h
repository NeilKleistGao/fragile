#ifndef __FRAGILE_TILE_MAP_H__
#define __FRAGILE_TILE_MAP_H__

#include "actor.h"
#include "tile/terrain_profile.h"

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
public:
	enum TerrainChannel : uint32_t {
		TERRAIN_NONE = 0,
		TERRAIN_SOLID = 1,
		TERRAIN_1 = 1 << 1,
		TERRAIN_2 = 1 << 2,
		TERRAIN_3 = 1 << 3,
		TERRAIN_4 = 1 << 4,
		TERRAIN_5 = 1 << 5,
		TERRAIN_6 = 1 << 6,
		TERRAIN_7 = 1 << 7,
		TERRAIN_8 = 1 << 8,
		TERRAIN_9 = 1 << 9,
		TERRAIN_10 = 1 << 10,
		TERRAIN_11 = 1 << 11,
		TERRAIN_12 = 1 << 12,
		TERRAIN_13 = 1 << 13,
		TERRAIN_14 = 1 << 14,
		TERRAIN_15 = 1 << 15,
		TERRAIN_16 = 1 << 16,
		TERRAIN_17 = 1 << 17,
		TERRAIN_18 = 1 << 18,
		TERRAIN_19 = 1 << 19,
		TERRAIN_20 = 1 << 20,
		TERRAIN_21 = 1 << 21,
		TERRAIN_22 = 1 << 22,
		TERRAIN_23 = 1 << 23,
		TERRAIN_24 = 1 << 24,
		TERRAIN_25 = 1 << 25,
		TERRAIN_26 = 1 << 26,
		TERRAIN_27 = 1 << 27,
		TERRAIN_28 = 1 << 28,
		TERRAIN_29 = 1 << 29,
		TERRAIN_30 = 1 << 30,
		TERRAIN_31 = 1u << 31,
	};

	static void register_editor_settings();

private:
	/**
	 * @brief Logs an error for every child that is not a TileMapLayer.
	 *
	 * Called at ready and whenever the child order changes.
	 */
	void validate_children() const;

	bool enable_y_sorting_recursively{ false };

protected:
	static void _bind_methods();

public:
	void _notification(int p_what);

	PackedStringArray _get_configuration_warnings() const override;

	void set_enable_y_sorting_recursively(bool flag);
	[[nodiscard]] bool get_enable_y_sorting_recursively() const { return enable_y_sorting_recursively; }
};

}	 // namespace fragile::framework

VARIANT_BITFIELD_CAST(fragile::framework::FTileMap::TerrainChannel);

#endif	// __FRAGILE_TILE_MAP_H__
