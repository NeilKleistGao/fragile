#include "fragile/framework/level.h"

#include "fragile/framework/actor.h"
#include "fragile/framework/character.h"
#include "fragile/framework/game_mode.h"
#include "fragile/framework/world.h"
#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"
#include "fragile/utils/type_check.h"

namespace fragile::framework {

void FLevel::_bind_methods() {
	ADD_METHOD(FLevel, add_actor, "actor");
	ADD_METHOD(FLevel, remove_actor, "actor");
	ADD_PREFAB_PROPERTY(FLevel, override_game_mode);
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
		add_actor(player);
		remove_actor(sp);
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

void FLevel::add_actor(FActor* actor) {
	if (actor == nullptr) {
		return;
	}

	for (const auto& v : actors) {
		if (const auto* act = cast_to<FActor>(v.get_validated_object()); act != nullptr && act->get_name() == actor->get_name()) {
			print_error(String("Duplicate actor name: ") + actor->get_name());
			return;
		}
	}

	actors.append(actor);
	if (actor->get_parent() == nullptr) {	 // an actor that already has a parent is only registered, not re-parented
		add_child(actor);
	}
}

void FLevel::remove_actor(FActor* actor) {
	if (actor == nullptr) {
		return;
	}

	for (int64_t i = 0; i < actors.size(); ++i) {
		if (cast_to<FActor>(actors[i].get_validated_object()) == actor) {
			actors.remove_at(i);
			remove_child(actor);
			return;
		}
	}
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

			for (const auto& node : get_children()) {
				if (auto* actor = cast_to<FActor>(node); actor != nullptr) {
					add_actor(actor);
				}
			}

			spawn_game_mode();
			if (game_mode != nullptr) {
				spawn_player_with_controller();
			}
		} break;

		case NOTIFICATION_PREDELETE: {
			// The scene tree frees the children; only drop the pointers so nothing can
			// reach a node that is already gone.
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

Ref<physics::FHitResult> FLevel::hit_first(const Vector2& point, uint32_t mask) const {
	// TODO: wipe out invisible ones (outside the screen)
	for (const auto& v : actors) {
		if (auto* actor = cast_to<FActor>(v.get_validated_object()); actor != nullptr && actor->can_be_collided()) {
			if (Ref<physics::FHitResult> res = actor->hit_point(point, mask); !res.is_null()) {
				return res;
			}
		}
	}

	return {};
}

Ref<physics::FHitResult> FLevel::hit_first(const Vector2& from, const Vector2& to, uint32_t mask) const {
	// TODO: wipe out invisible ones (outside the screen)
	for (const auto& v : actors) {
		if (auto* actor = cast_to<FActor>(v.get_validated_object()); actor != nullptr && actor->can_be_collided()) {
			if (Ref<physics::FHitResult> res = actor->hit_segment(from, to, mask); !res.is_null()) {
				return res;
			}
		}
	}

	return {};
}

}	 // namespace fragile::framework
