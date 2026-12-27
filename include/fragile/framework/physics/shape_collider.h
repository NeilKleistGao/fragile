#ifndef __FRAGILE_SHAPE_COLLIDER_H__
#define __FRAGILE_SHAPE_COLLIDER_H__

#include "fragile/framework/physics/collider.h"
#include "fragile/interface/interfaces.h"
#include "fragile/interface/shape.h"
#include "fragile/utils/register_helper.h"

#include <godot_cpp/classes/shape2d.hpp>

namespace fragile::framework::physics {

/**
 * @brief Abstract collider backed by a single Godot Shape2D.
 *
 * Holds the shared shape, debug drawing color and area-overlap signals
 * (@c on_actor_entered, @c on_actor_exited) for shape-based colliders such as
 * FAABB and FCircle. Subclasses provide the accepted Shape2D class name and
 * concrete AABB overlap test; solid blocking and collision signals live on
 * FAABB.
 */
class FShapeCollider : public FCollider, IMPLEMENTS(IShape) {
	GDCLASS(FShapeCollider, FCollider);

protected:
	static void _bind_methods();

	[[nodiscard]] virtual bool intersects_aabb(const Rect2& aabb) const;

public:
	void _notification(int p_what);

	[[nodiscard]] bool detect_aabb(const Rect2& aabb, uint32_t mask) const override;

	void emit_actor_entered_signal(FActor* actor, bool is_entered) override;

	FORWARD_PROPERTY_FROM(IShape, Ref<Shape2D>, shape);
	FORWARD_PROPERTY_FROM(IShape, Color, debug_color);
};

}	 // namespace fragile::framework::physics

#endif	// __FRAGILE_SHAPE_COLLIDER_H__
