#include "fragile/framework/tile_map.h"

#include "fragile/framework/tile/terrain_profile.h"
#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"

#include <godot_cpp/classes/tile_map_layer.hpp>

namespace fragile::framework {

void FTileMap::_bind_methods() {
	ADD_BOOL_PROPERTY(FTileMap, enable_y_sorting_recursively);
}

void FTileMap::validate_children() const {
	for (const auto& node : get_children()) {
		if (cast_to<TileMapLayer>(node) == nullptr && cast_to<physics::FTileCollider>(node) == nullptr) {
			print_error("FTileMap should only maintain TileMapLayer or FTileCollider.");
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
			utils::init_with<physics::FTileCollider>(this, "Tile Collider");
			break;
		default:;
	}
}

PackedStringArray FTileMap::_get_configuration_warnings() const {
	PackedStringArray warnings;
	for (const auto& node : get_children()) {
		if (cast_to<TileMapLayer>(node) == nullptr && cast_to<physics::FTileCollider>(node) == nullptr) {
			warnings.push_back("FTileMap should only maintain TileMapLayer or FTileCollider.");
		}
	}

	return warnings;
}
void FTileMap::set_enable_y_sorting_recursively(bool flag) {
	enable_y_sorting_recursively = flag;
	set_y_sort_enabled(flag);
	for (const auto& node : get_children()) {
		if (auto* layer = cast_to<TileMapLayer>(node); layer != nullptr) {
			layer->set_y_sort_enabled(flag);
		}
	}
}

}	 // namespace fragile::framework
