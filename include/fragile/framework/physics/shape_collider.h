#ifndef __FRAGILE_SHAPE_COLLIDER_H__
#define __FRAGILE_SHAPE_COLLIDER_H__

#include "fragile/framework/physics/collider.h"

#include <godot_cpp/classes/shape2d.hpp>
#include <optional>

namespace fragile::framework::physics {

/**
 * @brief Abstract collider backed by a single Godot Shape2D.
 *
 * Holds the shared shape, debug drawing color and single-actor signals
 * (@c on_actor_entered, @c on_actor_exited, @c actor_collision_begun,
 * @c actor_collision_ended) for shape-based colliders such as FAABB and
 * FCircle. Subclasses provide the accepted Shape2D class name and the
 * concrete segment/AABB intersection tests.
 */
class FShapeCollider : public FCollider {
	GDCLASS(FShapeCollider, FCollider);

private:
	/**
	 * @brief Connects the shape's "changed" signal to queue_redraw().
	 *
	 * A no-op when no shape is set, and never stacks duplicate connections
	 * for a shape that is already subscribed.
	 */
	void listen_to_shape_change();

protected:
	static void _bind_methods();

	/**
	 * @brief Shape defining the collider geometry; @c nullptr when none is set.
	 *
	 * Concrete subclasses constrain the accepted Shape2D subtype through
	 * get_shape_class_name(). Its "changed" signal is connected to
	 * queue_redraw() so editing the shape repaints the debug overlay.
	 */
	Ref<Shape2D> shape;

	/** @brief Fill color of the debug shape overlay; translucent white by default. */
	Color debug_color{ 1.0f, 1.0f, 1.0f, 0.25f };

	[[nodiscard]] virtual StringName get_shape_class_name() const;

	/**
	 * @brief Reports whether the segment from @p from to @p to crosses the shape.
	 *
	 * The returned array stores the global-space contact point and outward unit
	 * surface normal in that order.
	 *
	 * @param from Global-space segment start.
	 * @param to Global-space segment end.
	 * @return The global-space contact point followed by the outward unit
	 *         surface normal, or @c std::nullopt when the segment misses.
	 */
	[[nodiscard]] virtual std::optional<PackedVector2Array> intersects_segment(const Vector2& from, const Vector2& to) const;

	/**
	 * @brief Sweeps @p aabb by @p delta against this shape.
	 *
	 * The returned array stores the global-space center of @p aabb at the
	 * earliest contact time followed by the outward unit surface normal.
	 */
	[[nodiscard]] virtual std::optional<PackedVector2Array> sweep_aabb_shape(const Rect2& aabb, const Vector2& delta) const;

	[[nodiscard]] virtual bool intersects_aabb(const Rect2& aabb) const;

public:
	/**
	 * @brief Sets the shape defining this collider's geometry.
	 *
	 * Accepts @c nullptr - which clears the shape - and the Shape2D subtype
	 * named by get_shape_class_name(); any other shape class is refused with an
	 * error and the previous shape is kept. The "changed" subscription moves
	 * from the previous shape to the new one.
	 *
	 * @param s Shape to track, or @c nullptr to clear it.
	 */
	void set_shape(const Ref<Shape2D>& s);

	/** @brief Returns the shape defining this collider's geometry; @c nullptr when none is set. */
	[[nodiscard]] Ref<Shape2D> get_shape() const { return shape; }

	/** @brief Sets the fill color of the debug shape overlay and repaints it. */
	void set_debug_color(const Color& color);

	/** @brief Returns the fill color of the debug shape overlay. */
	[[nodiscard]] Color get_debug_color() const { return debug_color; }

	void _notification(int p_what);

	[[nodiscard]] TypedArray<FHitResult> hit_segment(const Vector2& from, const Vector2& to, uint32_t mask) const override;

	[[nodiscard]] TypedArray<FHitResult> sweep_aabb(const Rect2& aabb, const Vector2& delta, uint32_t mask) const override;

	[[nodiscard]] Vector<OverlapResult> detect_aabb(const Rect2& aabb, uint32_t mask) const override;

	void emit_actor_entered_signal(FActor* actor, bool is_entered, TileMapLayer* layer = nullptr) override;

	void emit_actor_collision_signal(FActor* actor, bool is_begun, TileMapLayer* layer = nullptr) override;
};

}	 // namespace fragile::framework::physics

#endif	// __FRAGILE_SHAPE_COLLIDER_H__
