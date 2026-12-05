#ifndef FRAGILE_TERRAIN_H
#define FRAGILE_TERRAIN_H

#include "../info.h"

#include <godot_cpp/core/gdvirtual.gen.inc>

namespace fragile::framework::tile {

class FTerrain : public FInfo {
	GDCLASS(FTerrain, FInfo);

protected:
	static void _bind_methods();

	GDVIRTUAL0R(bool, _is_solid);

public:
	virtual bool is_solid();	// FIXME: we need to return a shape and check if there is a collision, instead of just return a bool flag

	// TODO: pawn on the terrain
};

}	 // namespace fragile::framework::tile

#endif	//FRAGILE_TERRAIN_H
