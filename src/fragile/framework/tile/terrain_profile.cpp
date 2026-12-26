#include "fragile/framework/tile/terrain_profile.h"

#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/script.hpp>
#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/core/print_string.hpp>
#include <string>

namespace fragile::framework::tile {

void FTerrainProfile::_bind_methods() {
	ADD_METHOD(FTerrainProfile, attach_to_tree);
	ADD_STATIC_METHOD(FTerrainProfile, get_singleton);
	ADD_METHOD(FTerrainProfile, get_terrain_by_name, "name");
	ADD_METHOD(FTerrainProfile, get_terrain_by_channel, "index");

	BIND_BITFIELD_FLAG(TERRAIN_NONE);
	BIND_BITFIELD_FLAG(TERRAIN_0);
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

void FTerrainProfile::register_editor_settings() {
	auto* ps = ProjectSettings::get_singleton();
	if (ps == nullptr) {
		print_error("cannot load project settings.");
		return;
	}

	for (int i = 0; i < 32; ++i) {
		utils::init_project_setting(*ps, StringName{ "fragile/tile terrain channels/custom channel " } + StringName{ std::to_string(i).data() }, "");
	}

	if (utils::is_in_editor()) {
		ps->save();
	}
}

void FTerrainProfile::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_PREDELETE: {
			terrains.clear();
			predelete("TerrainProfile");
		} break;
	}
}

FTerrainProfile* FTerrainProfile::get_singleton() {
	const Engine* engine = Engine::get_singleton();
	// Registered by initialize_fragile_module() and unregistered when the node
	// is torn down (the scene tree owns it at runtime). Check first: asking for
	// a missing singleton name logs an engine error.
	if (engine == nullptr || !engine->has_singleton("TerrainProfile")) {
		return nullptr;
	}

	return cast_to<FTerrainProfile>(engine->get_singleton("TerrainProfile"));
}

void FTerrainProfile::attach_to_tree() {
	ATTACH_TO_TREE("TerrainProfile");
}

FTerrain* FTerrainProfile::get_terrain(const StringName& name) {
	if (name.is_empty()) {
		return nullptr;
	}

	if (const auto it = terrains.find(name); it != terrains.end()) {
		return it->value;
	}

	auto* ps = ProjectSettings::get_singleton();
	if (ps == nullptr) {
		print_error("cannot load project settings.");
		return nullptr;
	}

	for (const auto& ele : ps->get_global_class_list()) {
		const Dictionary dict = ele;
		if (StringName{ dict["name"] } != name) {
			continue;
		}

		const Ref<Script> script = ResourceLoader::get_singleton()->load(dict["path"]);
		if (script.is_null() || !script->can_instantiate()) {
			return nullptr;
		}

		if (auto* terrain = cast_to<FTerrain>(script->call("new")); terrain != nullptr) {
			add_child(terrain);
			terrains[name] = terrain;
			return terrain;
		}
		return nullptr;
	}

	return nullptr;
}

FTerrain* FTerrainProfile::get_terrain(int index) {
	if (index < 0 || index >= 32) {
		return nullptr;
	}

	auto* ps = ProjectSettings::get_singleton();
	if (ps == nullptr) {
		print_error("cannot load project settings.");
		return nullptr;
	}

	const String key = String{ "fragile/tile terrain channels/custom channel " } + String::num_int64(index);
	if (!ps->has_setting(key)) {
		return nullptr;
	}

	const StringName name = ps->get_setting(key);
	return get_terrain(name);
}

}	 // namespace fragile::framework::tile
