#include "fragile/framework/tile/terrain.h"

#include "fragile/utils/register_helper.h"

namespace fragile::framework::tile {

void FTerrain::_bind_methods() {
	GDVIRTUAL_BIND(_is_solid);
}

bool FTerrain::is_solid() {
	bool flag = false;
	GDVIRTUAL_CALL(_is_solid, flag);
	return flag;
}

}	 // namespace fragile::framework::tile
