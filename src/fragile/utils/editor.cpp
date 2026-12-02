#include "fragile/utils/editor.h"

#include <godot_cpp/classes/engine.hpp>

namespace fragile::utils {

bool is_in_editor() {
	const auto* engine = godot::Engine::get_singleton();
	return engine != nullptr && engine->is_editor_hint();
}

void init_project_setting(godot::ProjectSettings& ps, const godot::StringName& key, const godot::Variant& value) {
	if (!ps.has_setting(key)) {
		ps.set_setting(key, value);
	}

	ps.set_initial_value(key, value);
}

}	 // namespace fragile::utils
