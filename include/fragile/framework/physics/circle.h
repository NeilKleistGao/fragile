#ifndef __FRAGILE_CIRCLE_H__
#define __FRAGILE_CIRCLE_H__

#include "fragile/framework/physics/shape_collider.h"

namespace fragile::framework::physics {

/**
 * @brief Query-only circular detector backed by a CircleShape2D.
 *
 * Used for radial detection such as aggro ranges, explosion radii, and pickup
 * zones. Never participates in solid blocking collision.
 */
class FCircle : public FShapeCollider {
	GDCLASS(FCircle, FShapeCollider);

protected:
	static void _bind_methods();

	[[nodiscard]] StringName get_shape_class_name() const override;

	[[nodiscard]] bool intersects_aabb(const Rect2& aabb) const override;

public:
	FCircle();

	void _draw() override;
};

}	 // namespace fragile::framework::physics

#endif	// __FRAGILE_CIRCLE_H__
