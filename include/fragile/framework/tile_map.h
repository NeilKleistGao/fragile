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

	/**
	 * @brief Whether Y-sorting is enabled on this map and every layer child.
	 *
	 * Assigned through the @c enable_y_sorting_recursively property and
	 * applied to this actor and all TileMapLayer children by
	 * set_enable_y_sorting_recursively().
	 */
	bool enable_y_sorting_recursively{ false };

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

public:
	void _notification(int p_what);

	[[nodiscard]] PackedStringArray _get_configuration_warnings() const override;

	/**
	 * @brief Enables or disables Y-sorting on this map and all its layers.
	 *
	 * Sets the flag on this actor and on every TileMapLayer child so tiles
	 * and actors overlap correctly by their Y position.
	 *
	 * @param flag @c true to enable Y-sorting recursively.
	 */
	void set_enable_y_sorting_recursively(bool flag);
	/** @brief Returns whether Y-sorting is enabled on this map and all its layers. */
	[[nodiscard]] bool get_enable_y_sorting_recursively() const { return enable_y_sorting_recursively; }

	/**
	 * @brief Casts one point against the tiles of the configured collision layers.
	 *
	 * Only runs when @p mask overlaps this map's collision_layer. For every
	 * layer in collision_layers the point is converted to a tile coordinate;
	 * the collision polygons of the tile found there are tested in
	 * tile-local space, and the first polygon containing the point reports
	 * a hit naming this tile map.
	 *
	 * @param point Global-space point to test.
	 * @param mask Collision layers the query is interested in.
	 * @return A hit result naming this map, or an empty Ref when no tile
	 *         polygon contains the point.
	 */
	Ref<physics::FHitResult> hit_point(const Vector2& point, uint32_t mask) override;

	/**
	 * @brief Casts one segment against the tiles of the configured collision layers.
	 *
	 * The segment counterpart of hit_point(): only runs when @p mask overlaps
	 * this map's collision_layer. For every layer in collision_layers the
	 * tile cells between the segment's endpoints are tested; the collision
	 * polygons of the matching physics layers (with the cell's flip/transpose
	 * transforms applied) are crossed with the segment, and the first
	 * crossing reports a hit naming this tile map.
	 *
	 * @param from Global-space start of the segment.
	 * @param to Global-space end of the segment.
	 * @param mask Collision layers the query is interested in.
	 * @return A hit result naming this map, or an empty Ref when no tile
	 *         polygon is crossed.
	 */
	Ref<physics::FHitResult> hit_segment(const Vector2& from, const Vector2& to, uint32_t mask) override;

	/**
	 * @brief Reports whether this map takes part in collision queries.
	 *
	 * @return @c true when at least one collision layer is configured,
	 *         @c false for a map with empty collision_layers.
	 */
	bool can_be_collided() override;

	/** @brief Sets the paths of the TileMapLayer children used by collision queries. */
	void set_collision_layers(const TypedArray<NodePath>& layers) { collision_layers = layers; }
	/** @brief Returns the paths of the TileMapLayer children used by collision queries. */
	[[nodiscard]] TypedArray<NodePath> get_collision_layers() const { return collision_layers; }
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_TILE_MAP_H__
