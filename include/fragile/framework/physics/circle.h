#ifndef __FRAGILE_CIRCLE_H__
#define __FRAGILE_CIRCLE_H__

#include "fragile/framework/physics/shape_collider.h"

namespace fragile::framework::physics {

class FCircle : public FShapeCollider {
	GDCLASS(FCircle, FShapeCollider);

protected:
	static void _bind_methods();

	[[nodiscard]] StringName get_shape_class_name() const override;

	[[nodiscard]] std::optional<PackedVector2Array> intersects_segment(const Vector2& from, const Vector2& to) const override;

	[[nodiscard]] std::optional<PackedVector2Array> sweep_aabb_shape(const Rect2& aabb, const Vector2& delta) const override;

	[[nodiscard]] bool intersects_aabb(const Rect2& aabb) const override;

public:
	void _draw() override;
};

}	 // namespace fragile::framework::physics

#endif	// __FRAGILE_CIRCLE_H__
