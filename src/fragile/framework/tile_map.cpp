#include "fragile/framework/tile_map.h"

#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"

#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/tile_map_layer.hpp>
#include <string>

namespace fragile::framework {

void FTileMap::_bind_methods() {
	ADD_BOOL_PROPERTY(FTileMap, enable_y_sorting_recursively);

	BIND_BITFIELD_FLAG(TERRAIN_SOLID);
	BIND_BITFIELD_FLAG(TERRAIN_1);
	BIND_BITFIELD_FLAG(TERRAIN_2);
	BIND_BITFIELD_FLAG(TERRAIN_3);
	BIND_BITFIELD_FLAG(TERRAIN_4);
	BIND_BITFIELD_FLAG(TERRAIN_5);
	BIND_BITFIELD_FLAG(TERRAIN_6);
	BIND_BITFIELD_FLAG(TERRAIN_7);
	BIND_BITFIELD_FLAG(TERRAIN_8);
	BIND_BITFIELD_FLAG(TERRAIN_9);
	BIND_BITFIELD_FLAG(TERRAIN_10);
	BIND_BITFIELD_FLAG(TERRAIN_11);
	BIND_BITFIELD_FLAG(TERRAIN_12);
	BIND_BITFIELD_FLAG(TERRAIN_13);
	BIND_BITFIELD_FLAG(TERRAIN_14);
	BIND_BITFIELD_FLAG(TERRAIN_15);
	BIND_BITFIELD_FLAG(TERRAIN_16);
	BIND_BITFIELD_FLAG(TERRAIN_17);
	BIND_BITFIELD_FLAG(TERRAIN_18);
	BIND_BITFIELD_FLAG(TERRAIN_19);
	BIND_BITFIELD_FLAG(TERRAIN_20);
	BIND_BITFIELD_FLAG(TERRAIN_21);
	BIND_BITFIELD_FLAG(TERRAIN_22);
	BIND_BITFIELD_FLAG(TERRAIN_23);
	BIND_BITFIELD_FLAG(TERRAIN_24);
	BIND_BITFIELD_FLAG(TERRAIN_25);
	BIND_BITFIELD_FLAG(TERRAIN_26);
	BIND_BITFIELD_FLAG(TERRAIN_27);
	BIND_BITFIELD_FLAG(TERRAIN_28);
	BIND_BITFIELD_FLAG(TERRAIN_29);
	BIND_BITFIELD_FLAG(TERRAIN_30);
	BIND_BITFIELD_FLAG(TERRAIN_31);
}

void FTileMap::register_editor_settings() {
	auto* ps = ProjectSettings::get_singleton();
	if (ps == nullptr) {
		print_error("cannot load project settings.");
		return;
	}

	utils::init_project_setting(*ps, "fragile/tile terrain channels/channel solid", "FSolidTerrain");
	for (int i = 1; i < 32; ++i) {
		utils::init_project_setting(*ps, StringName{ "fragile/tile terrain channels/custom channel " } + StringName{ std::to_string(i).data() }, "");
	}

	if (utils::is_in_editor()) {
		ps->save();
	}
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

}	 // namespace fragile::framework
