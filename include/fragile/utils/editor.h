
#ifndef __FRAGILE_EDITOR_H__
#define __FRAGILE_EDITOR_H__

#include <algorithm>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/scene_tree.hpp>

// Ends a void function early while the scene is merely being edited, so
// gameplay setup (spawning levels, actors, players) never runs in the editor.
#define FRAGILE_RUNTIME_API                  \
	if (fragile::utils::is_in_editor()) return

#define ATTACH_TO_TREE(__NAME__)                                                         \
	if (is_inside_tree()) {                                                                \
		return;                                                                              \
	}                                                                                      \
                                                                                         \
	FRAGILE_RUNTIME_API;                                                                   \
                                                                                         \
	const auto* scene_tree = cast_to<SceneTree>(Engine::get_singleton()->get_main_loop()); \
	if (scene_tree == nullptr) {                                                           \
		return;                                                                              \
	}                                                                                      \
                                                                                         \
	set_name("TerrainProfile");                                                            \
	scene_tree->get_root()->add_child(this)

namespace fragile::utils {

/**
 * @brief Returns whether the extension currently runs inside the editor.
 *
 * Wraps Engine::is_editor_hint(); used by FRAGILE_RUNTIME_API to skip runtime
 * setup while the scene is only being edited. False in a game started from
 * the editor.
 *
 * @return @c true when running in the editor, @c false in a running game.
 */
bool is_in_editor();

/**
 * @brief Ensures one ProjectSettings entry exists without overwriting its value.
 *
 * Sets @p value only when @p key is missing, and always records it as the
 * setting's initial value so the editor can reset the setting back to the
 * default. Used by FTerrainProfile::register_editor_settings() to declare
 * the terrain-channel settings.
 *
 * @param ps Project settings to modify.
 * @param key Setting name to ensure exists.
 * @param value Default value, applied only when the setting is missing.
 */
void init_project_setting(godot::ProjectSettings& ps, const godot::StringName& key, const godot::Variant& value);

/**
 * @brief Adds a @p T child named @p name under @p parent unless one exists.
 *
 * Creates the node with memnew and adds it to @p parent; while the scene is
 * only being edited the new node's owner is set to the edited scene root so
 * it is saved with the scene.
 *
 * @tparam T Node type to look for and create.
 * @param parent Node that should receive the child.
 * @param name Name given to the created node.
 * @return The newly created child, or @c nullptr when @p parent already has
 *         a child of type @p T (nothing is created then).
 */
template <typename T>
T* init_with(godot::Node* parent, const godot::StringName& name) {
	if (const auto children = parent->get_children(); std::all_of(children.begin(), children.end(), [](const godot::Variant& node) {
				return godot::Object::cast_to<T>(node) == nullptr;
			})) {
		const auto comp = memnew(T);
		comp->set_name(name);
		parent->add_child(comp);

		if (is_in_editor()) {
			comp->set_owner(parent->get_tree()->get_edited_scene_root());
		}

		return comp;
	}

	return nullptr;
}

}	 // namespace fragile::utils

#endif	// __FRAGILE_EDITOR_H__
