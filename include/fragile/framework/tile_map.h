#ifndef __FRAGILE_TILE_MAP_H__
#define __FRAGILE_TILE_MAP_H__

#include "actor.h"
#include "godot_cpp/classes/tile_data.hpp"
#include "physics/hit_result.h"

namespace fragile::framework {

/**
 * @brief Actor that groups TileMapLayer children into one tile map.
 *
 * A thin container rather than a reimplementation of Godot's tile map: the
 * map itself lives in TileMapLayer children, while this actor only enforces
 * that rule. Any other child type is reported with an error at ready and on
 * child-order changes, and surfaces as a configuration warning in the
 * editor.
 */
class FTileMap : public FActor {
	GDCLASS(FTileMap, FActor)

private:
	/**
	 * @brief Logs an error for every child that is not a TileMapLayer.
	 *
	 * Called at ready and whenever the child order changes.
	 */
	void validate_children() const;

	bool enable_y_sorting_recursively{ false };

	TypedArray<NodePath> collision_layers{};

	static uint32_t get_tile_collision_layer(const Ref<TileSet>& set, const TileData* data);

	// Adopted from Godot 4.7
	static PackedVector2Array get_transformed_vertices(const PackedVector2Array& p_vertices, bool p_flip_h, bool p_flip_v, bool p_transpose, bool p_preserve_winding_order = false);

protected:
	static void _bind_methods();

public:
	void _notification(int p_what);

	[[nodiscard]] PackedStringArray _get_configuration_warnings() const override;

	void set_enable_y_sorting_recursively(bool flag);
	[[nodiscard]] bool get_enable_y_sorting_recursively() const { return enable_y_sorting_recursively; }

	Ref<physics::FHitResult> hit_point(const Vector2& point, uint32_t mask) override;

	bool can_be_collided() override;

	void set_collision_layers(const TypedArray<NodePath>& layers) { collision_layers = layers; }
	[[nodiscard]] TypedArray<NodePath> get_collision_layers() const { return collision_layers; }
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_TILE_MAP_H__
