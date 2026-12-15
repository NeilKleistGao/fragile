#ifndef __FRAGILE_CIRCLE_H__
#define __FRAGILE_CIRCLE_H__

#include "collider.h"

namespace fragile::framework::physics {

class FCircle : public FCollider {
	GDCLASS(FCircle, FCollider);

protected:
	static void _bind_methods();

	[[nodiscard]] StringName get_shape_class_name() const override;

	[[nodiscard]] std::optional<PackedVector2Array> intersects_segment(const Vector2& from, const Vector2& to) const override;

	[[nodiscard]] bool intersects_aabb(const Rect2& aabb) const override;

public:
	void _draw() override;
};

}	 // namespace fragile::framework::physics

#endif	// __FRAGILE_CIRCLE_H__
