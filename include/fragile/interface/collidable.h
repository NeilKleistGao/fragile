#ifndef __FRAGILE_COLLIDABLE_H__
#define __FRAGILE_COLLIDABLE_H__

#include "../global.h"
#include "fragile/framework/physics/hit_result.h"
#include "godot_cpp/classes/ref.hpp"

namespace fragile::interface {

class ICollidable {
public:
	virtual ~ICollidable() = default;
	/**
	 * @brief Reports whether this object can currently be collided with.
	 *
	 * The interface does not know what class implements it, so the default
	 * implementation recovers the Godot identity through
	 * @c dynamic_cast<Node*>(this): it answers @c true when a direct child
	 * of that node is an FAABB (the collision box actor) and @c false
	 * otherwise, including when the implementing class is not a Node at all.
	 * Override it to add class-specific rules.
	 *
	 * @return @c true when this object owns a direct FAABB child, @c false otherwise.
	 */
	[[nodiscard]] virtual bool can_be_collided();

	[[nodiscard]] virtual Ref<framework::physics::FHitResult> hit_point(const Vector2& point, uint32_t mask);
};

}	 // namespace fragile::interface

#endif	// __FRAGILE_COLLIDABLE_H__
