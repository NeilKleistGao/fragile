#ifndef __FRAGILE_TILE_COLLIDER_H__
#define __FRAGILE_TILE_COLLIDER_H__

#include "collider.h"

#include <godot_cpp/classes/tile_data.hpp>
#include <godot_cpp/classes/tile_set.hpp>

namespace fragile::framework::physics {

class FTileCollider : public FCollider {
	GDCLASS(FTileCollider, FCollider);

private:
	/**
	 * @brief Paths of the TileMapLayer children used by collision queries.
	 *
	 * Assigned through the @c collision_layers property; only the layers
	 * listed here are tested by hit_point(). Empty means the map cannot be
	 * hit at all (see can_be_collided()).
	 */
	TypedArray<NodePath> collision_layers{};

	/**
	 * @brief Returns the combined physics layers of one tile's collision polygons.
	 *
	 * ORs the collision_layer of every TileSet physics layer on which
	 * @p data has at least one collision polygon.
	 *
	 * @param set Tile set that defines the physics layers.
	 * @param data Tile to inspect; @c nullptr yields 0.
	 * @return The combined 2D physics layers, or 0 when the tile carries
	 *         no collision polygons.
	 */
	static uint32_t get_tile_collision_layer(const Ref<TileSet>& set, const TileData* data);

	// Adopted from Godot 4.7
	/**
	 * @brief Applies tile flip/transpose transforms to polygon vertices.
	 *
	 * Mirrors the engine's tile-shape transform: transposes first, then
	 * flips on X and/or Y. When @p p_preserve_winding_order is set and the
	 * transform mirrors the shape, the vertex order is reversed so the
	 * polygon keeps its winding.
	 *
	 * @param p_vertices Vertices to transform.
	 * @param p_flip_h Flip on the X axis.
	 * @param p_flip_v Flip on the Y axis.
	 * @param p_transpose Swap X and Y.
	 * @param p_preserve_winding_order Keep the polygon winding when the transform mirrors it.
	 * @return The transformed vertices.
	 */
	static PackedVector2Array get_transformed_vertices(const PackedVector2Array& p_vertices, bool p_flip_h, bool p_flip_v, bool p_transpose, bool p_preserve_winding_order = false);

protected:
	static void _bind_methods();

	[[nodiscard]] StringName get_shape_class_name() const override;

public:
	[[nodiscard]] Ref<FHitResult> hit_point(const Vector2& point, uint32_t mask) const override;

	[[nodiscard]] Ref<FHitResult> hit_segment(const Vector2& from, const Vector2& to, uint32_t mask) const override;

	/** @brief Sets the paths of the TileMapLayer children used by collision queries. */
	void set_collision_layers(const TypedArray<NodePath>& layers) { collision_layers = layers; }
	/** @brief Returns the paths of the TileMapLayer children used by collision queries. */
	[[nodiscard]] TypedArray<NodePath> get_collision_layers() const { return collision_layers; }
};

}	 // namespace fragile::framework::physics

#endif	// __FRAGILE_TILE_COLLIDER_H__
