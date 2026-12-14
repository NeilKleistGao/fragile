#ifndef __FRAGILE_COLLIDER_H__
#define __FRAGILE_COLLIDER_H__

#include "../component.h"
#include "hit_result.h"

#include <godot_cpp/classes/shape2d.hpp>

namespace fragile::framework::physics {

class FCollider : public FComponent {
	GDCLASS(FCollider, FComponent);

public:
	enum CollisionMode {
		NO_COLLISION,
		QUERY_ONLY,
		COLLISION_ONLY,
		QUERY_AND_COLLISION
	};

private:
	CollisionMode collision_mode{ COLLISION_ONLY };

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
	 * @brief Shape whose bounding box is drawn; @c nullptr when none is set.
	 *
	 * Only RectangleShape2D is accepted - see set_shape(). Its "changed"
	 * signal is connected to queue_redraw() so editing the shape repaints
	 * the box.
	 */
	Ref<Shape2D> shape;

	/** @brief Fill color of the drawn box; translucent white by default. */
	Color debug_color{ 1.0f, 1.0f, 1.0f, 0.25f };

	[[nodiscard]] virtual StringName get_shape_class_name() const;

	/**
	 * @brief Reports whether @p point lies inside the box.
	 *
	 * Tests the point against the polygon built by get_sensor_points();
	 * answers @c false when no shape is set or the parent is not an FActor.
	 *
	 * @param point Global-space point to test.
	 * @return @c true when the point is inside the box, @c false otherwise.
	 */
	[[nodiscard]] virtual bool contains(const Vector2& point) const;

	/**
	 * @brief Reports whether the segment from @p from to @p to crosses the box.
	 *
	 * Tests the segment against the polygon built by get_sensor_points(), the
	 * same geometry contains() uses, so point and segment queries agree. The
	 * crossing point is reported in global space through @p r_point.
	 *
	 * @param from Global-space segment start.
	 * @param to Global-space segment end.
	 * @param point Receives the global-space crossing point; may be @c nullptr.
	 * @return @c true when the segment crosses the box, @c false otherwise.
	 */
	[[nodiscard]] virtual bool intersects_segment(const Vector2& from, const Vector2& to, Vector2* point) const;

public:
	void set_collision_mode(CollisionMode mode) { collision_mode = mode; }
	[[nodiscard]] CollisionMode get_collision_mode() const { return collision_mode; }

	/**
	 * @brief Sets the shape whose bounding box is drawn.
	 *
	 * Accepts @c nullptr - which clears the box - and RectangleShape2D
	 * (including subclasses); any other shape class is refused with an error
	 * and the previous shape is kept. The "changed" subscription moves from
	 * the previous shape to the new one.
	 *
	 * @param s Shape to track, or @c nullptr to clear it.
	 */
	void set_shape(const Ref<Shape2D>& s);

	/** @brief Returns the shape whose bounding box is drawn; @c nullptr when none is set. */
	[[nodiscard]] Ref<Shape2D> get_shape() const { return shape; }

	/** @brief Sets the fill color of the drawn box and repaints it. */
	void set_debug_color(const Color& color);

	/** @brief Returns the fill color of the drawn box. */
	[[nodiscard]] Color get_debug_color() const { return debug_color; }

	void _notification(int p_what);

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
	[[nodiscard]] virtual Ref<FHitResult> hit_point(const Vector2& point, uint32_t mask) const;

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
	[[nodiscard]] virtual Ref<FHitResult> hit_segment(const Vector2& from, const Vector2& to, uint32_t mask) const;

	[[nodiscard]] virtual bool detect_point(const Vector2& point, uint32_t mask) const;
	// TODO: segment?

	/** @brief Sets the 2D physics layers this actor sits on. */
	void set_collision_layer(uint32_t layer) { collision_layer = layer; }
	/** @brief Returns the 2D physics layers this actor sits on. */
	[[nodiscard]] uint32_t get_collision_layer() const { return collision_layer; }

	/** @brief Sets the 2D physics layers this actor's own queries look for. */
	void set_collision_mask(uint32_t mask) { collision_mask = mask; }
	/** @brief Returns the 2D physics layers this actor's own queries look for. */
	[[nodiscard]] uint32_t get_collision_mask() const { return collision_mask; }
};

}	 // namespace fragile::framework::physics

VARIANT_ENUM_CAST(fragile::framework::physics::FCollider::CollisionMode);

#endif	// __FRAGILE_COLLIDER_H__
