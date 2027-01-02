#ifndef __FRAGILE_H__
#define __FRAGILE_H__

#define FRAGILE_MAJOR_VERSION 0
#define FRAGILE_MINOR_VERSION 1
#define FRAGILE_PATCH_VERSION 0

#if FRAGILE_MAJOR_VERSION == 0 && FRAGILE_MINOR_VERSION == 1
#define FRAGILE_EXPECTED_GODOT_MAJOR_VERSION 4
#define FRAGILE_EXPECTED_GODOT_MINOR_VERSION 7
#else
#define FRAGILE_EXPECTED_GODOT_MAJOR_VERSION 4
#define FRAGILE_EXPECTED_GODOT_MINOR_VERSION 7
#endif

// --- framework ---
#include "fragile/framework/actor.h"
#include "fragile/framework/ai_controller.h"
#include "fragile/framework/animator.h"
#include "fragile/framework/asset_loader.h"
#include "fragile/framework/camera.h"
#include "fragile/framework/character.h"
#include "fragile/framework/component.h"
#include "fragile/framework/controller.h"
#include "fragile/framework/enhanced_input.h"
#include "fragile/framework/game_mode.h"
#include "fragile/framework/info.h"
#include "fragile/framework/input_component.h"
#include "fragile/framework/level.h"
#include "fragile/framework/pawn.h"
#include "fragile/framework/physics/aabb.h"
#include "fragile/framework/physics/physics_world.h"
#include "fragile/framework/player_controller.h"
#include "fragile/framework/player_state.h"
#include "fragile/framework/room.h"
#include "fragile/framework/room_placeholder.h"
#include "fragile/framework/spawn_point.h"
#include "fragile/framework/teleporter.h"
#include "fragile/framework/tile/terrain_profile.h"
#include "fragile/framework/tile_map.h"
#include "fragile/framework/widget.h"
#include "fragile/framework/world.h"

// --- physics ---
#include "fragile/framework/physics/circle.h"
#include "fragile/framework/physics/shape_collider.h"
#include "fragile/framework/physics/tile_collider.h"

// --- top_down ---
#include "fragile/top_down/top_down_controller.h"
#include "fragile/top_down/top_down_movement_component.h"

#endif	// __FRAGILE_H__
