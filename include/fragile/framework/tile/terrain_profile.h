#ifndef __FRAGILE_TERRAIN_PROFILE_H__
#define __FRAGILE_TERRAIN_PROFILE_H__

#include "../../interface/interfaces.h"
#include "../../interface/singleton.h"
#include "../info.h"
#include "terrain.h"

namespace fragile::framework::tile {

/**
 * @brief Singleton registry that resolves terrain types by name or channel.
 *
 * Registered as the "TerrainProfile" engine singleton when the module
 * loads, so it exists for the whole process and never has to be placed in a
 * scene. Terrain classes (global scripts deriving from FTerrain) are looked
 * up through the project's global class list and cached per name; the
 * channel overloads map a terrain-channel index to its configured name via
 * the "fragile/tile terrain channels/" project settings.
 *
 * FTerrainProfile is registered as abstract: the only instance is the
 * singleton created by initialize_fragile_module().
 */
class FTerrainProfile : public Node, IMPLEMENTS(ISingleton<FTerrainProfile>) {
	GDCLASS(FTerrainProfile, Node);

public:
	/**
	 * @brief Bit flags for the 32 terrain channels a tile can be tagged with.
	 *
	 * Bound as a bitfield so properties can combine channels
	 * (TERRAIN_0 | TERRAIN_3); TERRAIN_NONE matches no channel. The channel
	 * index names a "fragile/tile terrain channels/" project setting that
	 * stores the terrain used for that channel (see get_terrain(int)).
	 */
	enum TerrainChannel : uint32_t {
		TERRAIN_NONE = 0,
		TERRAIN_0 = 1 << 0,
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

	/**
	 * @brief Registers one name setting per terrain channel in ProjectSettings.
	 *
	 * Ensures the "fragile/tile terrain channels/custom channel N" settings
	 * exist (32 channels, default empty) and, in the editor, saves the
	 * project settings afterwards. Called once by
	 * initialize_fragile_module().
	 */
	static void register_editor_settings();

private:
	/**
	 * @brief Terrain instances already resolved, keyed by global class name.
	 *
	 * Populated lazily by get_terrain(); the map is cleared when the profile
	 * is torn down.
	 */
	HashMap<StringName, FTerrain*> terrains;

protected:
	static void _bind_methods();

public:
	void _notification(int p_what);

	/**
	 * @brief Returns the "TerrainProfile" singleton.
	 *
	 * @return The singleton, or @c nullptr when the module is not initialized
	 *         or the singleton has already been torn down.
	 */
	static FTerrainProfile* get_singleton();

	/**
	 * @brief Parents the singleton under the scene tree root.
	 *
	 * Called deferred by register_singleton() in register_types.cpp because
	 * the SceneTree does not exist yet during module initialization.
	 * Runtime only - in the editor the profile has nothing to do. Idempotent,
	 * so calling it again once attached is harmless.
	 */
	void attach_to_tree();

	/**
	 * @brief Returns the terrain registered under @p name, creating it on first use.
	 *
	 * Looks @p name up in the project's global class list, instantiates the
	 * script found there (which must derive from FTerrain) and caches it.
	 *
	 * @param name Global class name of the terrain.
	 * @return The terrain instance, or @c nullptr when no matching global
	 *         class exists or its script cannot be instantiated.
	 */
	[[nodiscard]] FTerrain* get_terrain(const StringName& name);

	/**
	 * @brief Returns the terrain configured for terrain channel @p index.
	 *
	 * Reads the terrain name stored for the channel under the
	 * "fragile/tile terrain channels/" project settings group, then
	 * delegates to get_terrain(const StringName&).
	 *
	 * @param index Terrain channel index (0-31).
	 * @return The terrain instance, or @c nullptr when the channel names no
	 *         usable terrain.
	 */
	[[nodiscard]] FTerrain* get_terrain(int index);

	/** @brief Script-bound wrapper for get_terrain(const StringName&). */
	[[nodiscard]] FTerrain* get_terrain_by_name(const StringName& name) { return get_terrain(name); }

	/** @brief Script-bound wrapper for get_terrain(int). */
	[[nodiscard]] FTerrain* get_terrain_by_channel(int index) { return get_terrain(index); }
};

}	 // namespace fragile::framework::tile

VARIANT_BITFIELD_CAST(fragile::framework::tile::FTerrainProfile::TerrainChannel);

#endif	// __FRAGILE_TERRAIN_PROFILE_H__
