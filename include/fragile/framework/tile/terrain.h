#ifndef FRAGILE_TERRAIN_H
#define FRAGILE_TERRAIN_H

#include "../info.h"

#include <godot_cpp/core/gdvirtual.gen.inc>

namespace fragile::framework::tile {

/**
 * @brief Base class for the terrain types a tile can be made of.
 *
 * A terrain is an FInfo describing one terrain kind (grass, water, ...);
 * concrete terrains are written as global scripts deriving from FTerrain
 * and instantiated on demand by FTerrainProfile::get_terrain(). It carries
 * no behavior yet - pawn-on-terrain handling is planned.
 */
class FTerrain : public FInfo {
	GDCLASS(FTerrain, FInfo);

protected:
	static void _bind_methods();

public:
	// TODO: pawn on the terrain
};

}	 // namespace fragile::framework::tile

#endif	//FRAGILE_TERRAIN_H
