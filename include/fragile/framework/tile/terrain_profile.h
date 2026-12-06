#ifndef __FRAGILE_TERRAIN_PROFILE_H__
#define __FRAGILE_TERRAIN_PROFILE_H__

#include "../../interface/interfaces.h"
#include "../../interface/singleton.h"
#include "../info.h"
#include "terrain.h"

namespace fragile::framework::tile {

class FTerrainProfile : public FInfo, IMPLEMENTS(ISingleton<FTerrainProfile>) {
	GDCLASS(FTerrainProfile, FInfo);

public:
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

	static void register_editor_settings();

private:
	HashMap<StringName, FTerrain*> terrains;

protected:
	static void _bind_methods();

public:
	void _notification(int p_what);

	static FTerrainProfile* get_singleton();

	void attach_to_tree();

	[[nodiscard]] FTerrain* get_terrain(const StringName& name);
	[[nodiscard]] FTerrain* get_terrain(int index);
};

}	 // namespace fragile::framework::tile

VARIANT_BITFIELD_CAST(fragile::framework::tile::FTerrainProfile::TerrainChannel);

#endif	// __FRAGILE_TERRAIN_PROFILE_H__
