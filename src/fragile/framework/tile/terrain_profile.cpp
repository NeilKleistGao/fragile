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

			// The scene tree owns this node at runtime and frees it before the module
			// terminator runs. Remove the engine singleton entry now: leaving a raw
			// pointer there would make get_singleton() hand out a dangling object for
			// the rest of the teardown.
			Engine* engine = Engine::get_singleton();
			if (engine == nullptr || !engine->has_singleton("TerrainProfile")) {
				return;
			}
			if (engine->get_singleton("TerrainProfile") == this) {
				engine->unregister_singleton("TerrainProfile");
			}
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
	if (is_inside_tree()) {
		return;
	}

	FRAGILE_RUNTIME_API;

	const auto* scene_tree = cast_to<SceneTree>(Engine::get_singleton()->get_main_loop());
	if (scene_tree == nullptr) {
		// The main loop is created after module initialization; the deferred
		// call normally runs once it exists. Doctool-style runs have none.
		return;
	}

	set_name("TerrainProfile");
	scene_tree->get_root()->add_child(this);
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
