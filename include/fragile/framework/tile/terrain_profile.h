#ifndef __FRAGILE_TERRAIN_PROFILE_H__
#define __FRAGILE_TERRAIN_PROFILE_H__

#include "../../interface/interfaces.h"
#include "../../interface/singleton.h"
#include "../info.h"
#include "terrain.h"

namespace fragile::framework::tile {

class FTerrainProfile : public FInfo, IMPLEMENTS(ISingleton<FTerrainProfile>) {
	GDCLASS(FTerrainProfile, FInfo);

private:
	HashMap<StringName, FTerrain*> terrains;

protected:
	static void _bind_methods();

public:
	void _notification(int p_what);

	static FTerrainProfile* get_singleton();

	void attach_to_tree();

	[[nodiscard]] FTerrain* get_terrain(const StringName& name);
};

}	 // namespace fragile::framework::tile

#endif	// __FRAGILE_TERRAIN_PROFILE_H__
