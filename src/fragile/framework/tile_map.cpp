#include "fragile/framework/tile_map.h"

#include "fragile/utils/editor.h"

#include <godot_cpp/classes/tile_map_layer.hpp>

namespace fragile::framework {

void FTileMap::_bind_methods() {
}

void FTileMap::validate_children() const {
	for (const auto& node : get_children()) {
		if (cast_to<TileMapLayer>(node) == nullptr) {
			print_error("FTileMap should only maintain TileMapLayer layers.");
		}
	}
}

void FTileMap::_notification(int p_what) {
	FActor::_notification(p_what);

	switch (p_what) {
		case NOTIFICATION_CHILD_ORDER_CHANGED:
			validate_children();
			if (utils::is_in_editor()) {
				update_configuration_warnings();
			}
			break;
		case NOTIFICATION_READY:
			validate_children();
			break;
		default:;
	}
}

PackedStringArray FTileMap::_get_configuration_warnings() const {
	PackedStringArray warnings;
	for (const auto& node : get_children()) {
		if (cast_to<TileMapLayer>(node) == nullptr) {
			warnings.push_back("FTileMap should only maintain TileMapLayer layers.");
		}
	}

	return warnings;
}

}	 // namespace fragile::framework
