#include "fragile/framework/level.h"

#include "fragile/framework/character.h"
#include "fragile/framework/game_mode.h"
#include "fragile/framework/world.h"
#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"
#include "fragile/utils/type_check.h"

namespace fragile::framework {

void FLevel::_bind_methods() {
	ADD_PREFAB_PROPERTY(FLevel, override_game_mode);
}

void FLevel::collect_room_placeholders() {
	room_placeholders.clear();
	for (const auto& node : get_children()) {
		if (auto* placeholder = cast_to<FRoomPlaceholder>(node); placeholder != nullptr) {
			room_placeholders.push_back(placeholder);
		}
	}
}

void FLevel::spawn_game_mode() {
	auto game_mode_prefab = override_game_mode;
	if (game_mode_prefab.is_null()) {
		const auto* world = FWorld::get_current_world();
		if (world == nullptr) {
			print_error(String{ "Cannot load default game mode: current world not found." });
			return;
		}
		game_mode_prefab = world->get_game_mode_prefab();
	}

	if (auto* game_mode = utils::instantiate<FGameMode>(game_mode_prefab); game_mode != nullptr) {
		this->game_mode = game_mode;
		add_child(game_mode);
	}
	else {
		print_error(String{ "No game mode specified." });
	}
}

void FLevel::spawn_player_with_controller() {
	const auto& character_prefab = game_mode->get_character_prefab();
	if (auto* character = utils::instantiate<FCharacter>(character_prefab); character != nullptr) {
		auto* sp = load_spawn_point();
		if (sp == nullptr) {
			print_error("no character spawn point specified.");
			character->queue_free();
			return;
		}

		player = character;
		player->set_position(sp->get_position());
		add_child(player);
		remove_child(sp);
		sp->queue_free();
	}

	const auto& controller_prefab = game_mode->get_controller_prefab();
	if (auto* ctrl = utils::instantiate<FPlayerController>(controller_prefab); ctrl != nullptr) {
		controller = ctrl;
		add_child(controller);

		const auto& player_state_prefab = game_mode->get_player_state_prefab();
		if (auto* state = utils::instantiate<FPlayerState>(player_state_prefab); state != nullptr) {
			ctrl->set_player_state(state);
		}
		else {
			print_error("no player state specified.");
		}
	}

	if (player != nullptr && controller != nullptr) {
		controller->control(player);
	}
}

FSpawnPoint* FLevel::load_spawn_point() const {
	for (const auto& node : get_children()) {
		if (auto* sp = cast_to<FSpawnPoint>(node); sp != nullptr) {
			return sp;
		}
	}

	return nullptr;
}

void FLevel::set_override_game_mode(const Ref<PackedScene>& prefab) {
	if (prefab.is_null()) {
		override_game_mode = nullptr;
		return;
	}

	if (utils::is_scene_root_derived_from(prefab, StringName{ "FGameMode" })) {
		override_game_mode = prefab;
		return;
	}

	print_error("cannot set override_game_mode: the scene root does not derive from FGameMode.");
}

Ref<PackedScene> FLevel::get_override_game_mode() const {
	return override_game_mode;
}

void FLevel::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_READY: {
			FRAGILE_RUNTIME_API;

			collect_room_placeholders();
			spawn_game_mode();
			if (game_mode != nullptr) {
				spawn_player_with_controller();
			}
		} break;

		case NOTIFICATION_PREDELETE: {
			// The scene tree frees the children; only drop the pointers so nothing can
			// reach a node that is already gone.
			room_placeholders.clear();
			game_mode = nullptr;
			player = nullptr;
			controller = nullptr;
		} break;
	}
}

FCharacter* FLevel::get_player_character() const {
	return player;
}

FController* FLevel::get_player_controller() const {
	return controller;
}

}	 // namespace fragile::framework
