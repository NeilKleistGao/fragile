#ifndef __FRAGILE_CIRCLE_H__
#define __FRAGILE_CIRCLE_H__

#include "collider.h"

namespace fragile::framework::physics {

class FCircle : public FCollider {
	GDCLASS(FCircle, FCollider);

protected:
	static void _bind_methods();

	[[nodiscard]] StringName get_shape_class_name() const override;

	[[nodiscard]] bool contains(const Vector2& point) const override;

	[[nodiscard]] bool intersects_segment(const Vector2& from, const Vector2& to, Vector2* point) const override;

public:
	void _draw() override;
};

}	 // namespace fragile::framework::physics

#endif	// __FRAGILE_CIRCLE_H__
