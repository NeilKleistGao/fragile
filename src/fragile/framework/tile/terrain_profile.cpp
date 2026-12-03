#include "fragile/framework/tile/terrain_profile.h"

#include "fragile/framework/tile/solid_terrain.h"
#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/window.hpp>

namespace fragile::framework::tile {

void FTerrainProfile::_bind_methods() {
	ADD_METHOD(FTerrainProfile, attach_to_tree);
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
	if (terrains.find(name) == terrains.end()) {
		if (name == StringName{ "FSolidTerrain" }) {
			terrains[name] = memnew(FSolidTerrain);
			add_child(terrains[name]);
		}
		else {
			// TODO
		}
	}

	return terrains[name];
}

}	 // namespace fragile::framework::tile
