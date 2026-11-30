#ifndef __FRAGILE_TILE_MAP_H__
#define __FRAGILE_TILE_MAP_H__

#include "actor.h"

namespace fragile::framework {

class FTileMap : public FActor {
	GDCLASS(FTileMap, FActor)
private:
	void validate_children() const;

protected:
	static void _bind_methods();

public:
	void _notification(int p_what);

	PackedStringArray _get_configuration_warnings() const override;
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_TILE_MAP_H__
