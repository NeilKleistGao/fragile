#ifndef __FRAGILE_COLLIDABLE_H__
#define __FRAGILE_COLLIDABLE_H__

#include "../global.h"
#include "fragile/framework/physics/hit_result.h"
#include "godot_cpp/classes/ref.hpp"

namespace fragile::interface {

/**
 * @brief Interface for objects that collision queries can hit.
 *
 * Implemented through IMPLEMENTS(ICollidable) by the collidable framework
 * classes (FActor and its subclasses, e.g. FTileMap). The query entry
 * points are hit_point() and hit_segment(); FLevel::hit_first() walks the
 * level's registered actors through them.
 */
class ICollidable {
public:
	virtual ~ICollidable() = default;
	/**
	 * @brief Reports whether this object can currently be collided with.
	 *
	 * The interface does not know what class implements it, so the default
	 * implementation recovers the Godot identity through
	 * @c dynamic_cast<FActor*>(this): it answers @c true when a direct child
	 * of that actor is an FAABB (the collision box actor) and @c false
	 * otherwise, including when the implementing class is not an FActor at
	 * all. Override it to add class-specific rules.
	 *
	 * @return @c true when this object owns a direct FAABB child, @c false otherwise.
	 */
	[[nodiscard]] virtual bool can_be_collided();

	/**
	 * @brief Casts one global-space point against this object's collision geometry.
	 *
	 * The query only reports a hit when @p mask overlaps the object's
	 * collision layer. The default implementation reports no hit;
	 * subclasses test their own geometry (FActor against its FAABB box,
	 * FTileMap against the tiles of its collision layers).
	 *
	 * @param point Global-space point to test.
	 * @param mask Collision layers the query is interested in.
	 * @return A hit result naming this object, or an empty Ref when the
	 *         point does not hit it or the layer does not match.
	 */
	[[nodiscard]] virtual Ref<framework::physics::FHitResult> hit_point(const Vector2& point, uint32_t mask);

	/**
	 * @brief Casts one global-space segment against this object's collision geometry.
	 *
	 * The segment counterpart of hit_point(): the query only reports a hit
	 * when @p mask overlaps the object's collision layer. The default
	 * implementation reports no hit; subclasses test their own geometry
	 * (FActor against its FAABB box, FTileMap against the tiles of its
	 * collision layers).
	 *
	 * @param from Global-space start of the segment.
	 * @param to Global-space end of the segment.
	 * @param mask Collision layers the query is interested in.
	 * @return A hit result naming this object, or an empty Ref when the
	 *         segment does not hit it or the layer does not match.
	 */
	[[nodiscard]] virtual Ref<framework::physics::FHitResult> hit_segment(const Vector2& from, const Vector2& to, uint32_t mask);
};

}	 // namespace fragile::interface

#endif	// __FRAGILE_COLLIDABLE_H__
