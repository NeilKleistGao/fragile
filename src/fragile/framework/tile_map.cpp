#include "fragile/framework/tile_map.h"

#include "fragile/framework/tile/terrain_profile.h"
#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"

#include <godot_cpp/classes/tile_data.hpp>
#include <godot_cpp/classes/tile_map_layer.hpp>

namespace fragile::framework {

void FTileMap::_bind_methods() {
	ADD_BOOL_PROPERTY(FTileMap, enable_y_sorting_recursively);
}

uint32_t FTileMap::get_tile_collision_layer(const Ref<TileSet>& set, const TileData* data) {
	if (data == nullptr) {
		return 0;
	}

	uint32_t res = 0;
	for (int i = 0; i < set->get_physics_layers_count(); ++i) {
		if (data->get_collision_polygons_count(i) > 0) {
			res |= set->get_physics_layer_collision_layer(i);
		}
	}

	return res;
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
void FTileMap::set_enable_y_sorting_recursively(bool flag) {
	enable_y_sorting_recursively = flag;
	set_y_sort_enabled(flag);
	for (const auto& node : get_children()) {
		if (auto* layer = cast_to<TileMapLayer>(node); layer != nullptr) {
			layer->set_y_sort_enabled(flag);
		}
	}
}

Ref<physics::FHitResult> FTileMap::hit_point(const Vector2& point, uint32_t mask) {
	Ref<physics::FHitResult> res;
	const auto profile = tile::FTerrainProfile::get_singleton();
	if (profile == nullptr) {
		return res;
	}

	for (const auto& node : get_children()) {
		if (const auto* layer = cast_to<TileMapLayer>(node); layer != nullptr) {
			const auto coord = layer->local_to_map(layer->to_local(point));
			if (const auto* data = layer->get_cell_tile_data(coord); data != nullptr && get_tile_collision_layer(layer->get_tile_set(), data) & mask) {
				if (const int index = data->get_custom_data("fragile terrain"); index > 0) {
					if (auto* terrain = (index == tile::FTerrainProfile::TERRAIN_SOLID) ? profile->get_terrain("FSolidTerrain") : profile->get_terrain(index); terrain != nullptr && terrain->is_solid()) {
						res.instantiate();
						res->set_hit_actor(this);
						break;
					}
				}
			}
		}
	}

	return res;
}

bool FTileMap::can_be_collided() {
	return true;	// FIXME: check filter
}

}	 // namespace fragile::framework
