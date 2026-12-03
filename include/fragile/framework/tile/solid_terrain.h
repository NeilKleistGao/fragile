#ifndef __FRAGILE_SOLID_TERRAIN_H__
#define __FRAGILE_SOLID_TERRAIN_H__

#include "terrain.h"

namespace fragile::framework::tile {

class FSolidTerrain : public FTerrain {
	GDCLASS(FSolidTerrain, FTerrain);

protected:
	static void _bind_methods();

public:
	bool is_solid() override;
};

}	 // namespace fragile::framework::tile

#endif	// __FRAGILE_SOLID_TERRAIN_H__
