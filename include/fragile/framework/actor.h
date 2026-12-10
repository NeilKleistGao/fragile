#ifndef __FRAGILE_FRAMEWORK_ACTOR_H__
#define __FRAGILE_FRAMEWORK_ACTOR_H__

#include "fragile/global.h"
#include "fragile/interface/collidable.h"
#include "fragile/interface/interfaces.h"

#include <godot_cpp/classes/node2d.hpp>

namespace fragile::framework {
namespace physics {
class FAABB;
}

/**
 * @brief Base class for objects that can be placed or spawned in a level.
 *
 * Mirrors Unreal Engine's AActor: the basic building block of the game
 * world. An actor lives inside an FLevel and can be spawned at runtime by
 * class name (FLevel::spawn_actor).
 */
class FActor : public Node2D, IMPLEMENTS(ICollidable) {
	GDCLASS(FActor, Node2D)

private:
	/**
	 * @brief 2D physics layers this actor sits on, as a bit mask.
	 *
	 * Assigned through the @c collision_layer property (a physics-layer
	 * picker). A point query only reports this actor when its mask overlaps
	 * these layers (see hit_point()).
	 */
	uint32_t collision_layer{ 0 };

	/**
	 * @brief 2D physics layers this actor's own queries look for, as a bit mask.
	 *
	 * Assigned through the @c collision_mask property (a physics-layer
	 * picker). Movement components test their collision probes against these
	 * layers (e.g. FTopDownMovementComponent through FLevel::hit_first()).
	 */
	uint32_t collision_mask{ 0 };

protected:
	static void _bind_methods();

public:
	/** @brief Sets the 2D physics layers this actor sits on. */
	void set_collision_layer(uint32_t layer) { collision_layer = layer; }
	/** @brief Returns the 2D physics layers this actor sits on. */
	[[nodiscard]] uint32_t get_collision_layer() const { return collision_layer; }

	/** @brief Sets the 2D physics layers this actor's own queries look for. */
	void set_collision_mask(uint32_t mask) { collision_mask = mask; }
	/** @brief Returns the 2D physics layers this actor's own queries look for. */
	[[nodiscard]] uint32_t get_collision_mask() const { return collision_mask; }

	/**
	 * @brief Casts one point against this actor's collision box.
	 *
	 * Reports a hit naming this actor when @p mask overlaps collision_layer
	 * and the point lies inside the actor's FAABB child.
	 *
	 * @param point Global-space point to test.
	 * @param mask Collision layers the query is interested in.
	 * @return A hit result naming this actor, or an empty Ref when the
	 *         point misses or the layer does not match.
	 */
	Ref<physics::FHitResult> hit_point(const Vector2& point, uint32_t mask) override;

	/**
	 * @brief Casts one segment against this actor's collision box.
	 *
	 * The segment counterpart of hit_point(): reports a hit naming this actor
	 * when @p mask overlaps collision_layer and the segment crosses the
	 * actor's FAABB child; the crossing point becomes the hit point.
	 *
	 * @param from Global-space start of the segment.
	 * @param to Global-space end of the segment.
	 * @param mask Collision layers the query is interested in.
	 * @return A hit result naming this actor, or an empty Ref when the
	 *         segment misses or the layer does not match.
	 */
	Ref<physics::FHitResult> hit_segment(const Vector2& from, const Vector2& to, uint32_t mask) override;

	/**
	 * @brief Returns the actor's collision box.
	 *
	 * @return The first FAABB child, or @c nullptr when the actor has none.
	 */
	physics::FAABB* get_aabb() const;
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_FRAMEWORK_ACTOR_H__
