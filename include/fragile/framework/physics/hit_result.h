#ifndef __FRAGILE_HIT_RESULT_H__
#define __FRAGILE_HIT_RESULT_H__

#include "fragile/global.h"

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/tile_map_layer.hpp>

namespace fragile::framework {
class FActor;

namespace physics {

class FCollider;

/**
 * @brief Outcome of a segment-collision query: the actor that was hit.
 *
 * Produced and returned by FCollider::hit_segment() and collected by
 * FPhysicsWorld::hit_all(); the caller inspects it through get_hit_actor().
 * A non-null Ref means the query hit
 * something, an empty Ref means it did not. The hit actor, contact point and
 * outward surface normal are recorded.
 */
class FHitResult : public RefCounted {
	GDCLASS(FHitResult, RefCounted);

private:
	FCollider* hit_collider{ nullptr };

	/** @brief TileMapLayer hit by a tile-map query; @c nullptr for non-tile colliders. */
	TileMapLayer* hit_layer{ nullptr };

	/**
	 * @brief Contact position recorded in the hit; (0, 0) until it is set.
	 */
	Vector2 hit_point{};

	/** @brief Outward unit surface normal at the contact. */
	Vector2 hit_normal{};

protected:
	static void _bind_methods();

public:
	/** @brief Sets the collider reported as hit. */
	void set_hit_collider(FCollider* collider) { hit_collider = collider; }

	/** @brief Returns the collider reported as hit; @c nullptr when none was hit. */
	[[nodiscard]] FCollider* get_hit_collider() const { return hit_collider; }

	/** @brief Sets the TileMapLayer reported as hit. */
	void set_hit_layer(TileMapLayer* layer) { hit_layer = layer; }

	/** @brief Returns the TileMapLayer reported as hit; @c nullptr for non-tile colliders. */
	[[nodiscard]] TileMapLayer* get_hit_layer() const { return hit_layer; }

	/** @brief Sets the contact position recorded in the hit. */
	void set_hit_point(const Vector2& pos) { hit_point = pos; }
	/** @brief Returns the contact position recorded in the hit. */
	[[nodiscard]] Vector2 get_hit_point() const { return hit_point; }

	/** @brief Sets the outward unit surface normal at the contact. */
	void set_hit_normal(const Vector2& normal) { hit_normal = normal; }
	/** @brief Returns the outward unit surface normal at the contact. */
	[[nodiscard]] Vector2 get_hit_normal() const { return hit_normal; }
};

}	 // namespace physics
}	 // namespace fragile::framework
#endif	// __FRAGILE_HIT_RESULT_H__
