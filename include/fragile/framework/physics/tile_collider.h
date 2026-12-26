#ifndef __FRAGILE_TILE_COLLIDER_H__
#define __FRAGILE_TILE_COLLIDER_H__

#include "fragile/framework/physics/collider.h"

#include <godot_cpp/classes/tile_data.hpp>
#include <godot_cpp/classes/tile_map_layer.hpp>
#include <godot_cpp/classes/tile_set.hpp>

namespace fragile::framework::physics {

/**
 * @brief Collider that tests segments and AABBs against TileMapLayer children.
 *
 * Separates solid collision layers (@c collision_layers) from area-query layers
 * (@c query_layers) and includes the hit/overlapped TileMapLayer in its signals.
 *
 * @note TileMapLayer nodes are assumed to be axis-aligned (no rotation or skew),
 *       so global-space query AABBs remain axis-aligned rectangles after
 *       transforming into a layer's local space.
 */
class FTileCollider : public FCollider {
	GDCLASS(FTileCollider, FCollider);

private:
	/**
	 * @brief Paths of the TileMapLayer nodes used for solid collision sweeps.
	 *
	 * Assigned through the @c collision_layers property; only the layers listed
	 * here are tested by hit_segment(). Empty means the map cannot block
	 * movement.
	 */
	TypedArray<NodePath> collision_layers{};

	/**
	 * @brief Paths of the TileMapLayer nodes used for area overlap queries.
	 *
	 * Assigned through the @c query_layers property; only the layers listed here
	 * are tested by detect_aabb(). Empty means the map triggers no area
	 * enter/exit signals.
	 */
	TypedArray<NodePath> query_layers{};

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

	/**
	 * @brief Reports whether an axis-aligned rectangle intersects a simple (possibly concave) polygon.
	 *
	 * Assumes the query rectangle stays axis-aligned in tile-local space (i.e.
	 * the owning TileMapLayer has no rotation or skew).
	 */
	[[nodiscard]] static bool intersect_polygon(const Rect2& rect, const PackedVector2Array& polygon);

	/**
	 * @brief Finds the closest segment hit within a single TileMapLayer.
	 */
	[[nodiscard]] Ref<FHitResult> hit_segment_in_layer(const TileMapLayer& layer, const Vector2& from, const Vector2& to, uint32_t mask) const;

	/**
	 * @brief Finds the closest swept-AABB hit within a single TileMapLayer.
	 */
	[[nodiscard]] Ref<FHitResult> sweep_aabb_in_layer(const TileMapLayer& layer, const Rect2& aabb, const Vector2& delta, uint32_t mask) const;

	/**
	 * @brief Reports whether @p aabb overlaps any matching tile polygon in a single TileMapLayer.
	 *
	 * Assumes @p layer has no rotation or skew so @p aabb maps to an axis-aligned
	 * rectangle in @p layer's local space.
	 */
	[[nodiscard]] bool detect_aabb_in_layer(const TileMapLayer& layer, const Rect2& aabb, uint32_t mask) const;

protected:
	static void _bind_methods();

public:
	[[nodiscard]] TypedArray<FHitResult> hit_segment(const Vector2& from, const Vector2& to, uint32_t mask) const override;

	[[nodiscard]] TypedArray<FHitResult> sweep_aabb(const Rect2& aabb, const Vector2& delta, uint32_t mask) const override;

	[[nodiscard]] Vector<OverlapResult> detect_aabb(const Rect2& aabb, uint32_t mask) const override;

	void emit_actor_entered_signal(FActor* actor, bool is_entered, TileMapLayer* layer = nullptr) override;

	void emit_actor_collision_signal(FActor* actor, bool is_begun, TileMapLayer* layer = nullptr) override;

	/** @brief Sets the paths of the TileMapLayer nodes used for solid collisions. */
	void set_collision_layers(const TypedArray<NodePath>& layers) { collision_layers = layers; }
	/** @brief Returns the paths of the TileMapLayer nodes used for solid collisions. */
	[[nodiscard]] TypedArray<NodePath> get_collision_layers() const { return collision_layers; }

	/** @brief Sets the paths of the TileMapLayer nodes used for area overlap queries. */
	void set_query_layers(const TypedArray<NodePath>& layers) { query_layers = layers; }
	/** @brief Returns the paths of the TileMapLayer nodes used for area overlap queries. */
	[[nodiscard]] TypedArray<NodePath> get_query_layers() const { return query_layers; }
};

}	 // namespace fragile::framework::physics

#endif	// __FRAGILE_TILE_COLLIDER_H__
