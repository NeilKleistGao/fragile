#ifndef __FRAGILE_COLLIDER_H__
#define __FRAGILE_COLLIDER_H__

#include "../actor.h"
#include "../component.h"
#include "hit_result.h"

#include <godot_cpp/classes/shape2d.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <optional>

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
	 * picker). A segment query only reports this actor when its mask overlaps
	 * these layers (see hit_segment()).
	 */
	uint32_t collision_layer{ 0 };

	/**
	 * @brief 2D physics layers this actor's own queries look for, as a bit mask.
	 *
	 * Assigned through the @c collision_mask property (a physics-layer
	 * picker). Movement components test their collision probes against these
	 * layers (e.g. FTopDownMovementComponent through FPhysicsWorld::hit_all()).
	 */
	uint32_t collision_mask{ 0 };

	/**
	 * @brief Instance IDs of query colliders currently overlapped by this collider.
	 *
	 * Values are reset to @c false at the start of try_enter_areas() and marked
	 * @c true for every area still overlapping; entries remaining @c false emit
	 * @c on_actor_exited and are removed.
	 */
	HashMap<uint64_t, bool> entered_areas{};

	/**
	 * @brief Instance IDs of solid colliders currently in contact with this collider.
	 *
	 * Each entry counts consecutive physics steps without a recorded contact
	 * (incremented by begin_collision_step() and reset to 0 by
	 * record_collisions()). A 1-step grace window absorbs the zero-length sweep
	 * after velocity projection while pushing against an obstacle; entries
	 * exceeding 1 emit @c actor_collision_ended and are removed by
	 * try_end_collisions().
	 */
	HashMap<uint64_t, uint32_t> colliding_colliders{};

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
	 * @brief Reports whether the segment from @p from to @p to crosses the box.
	 *
	 * Tests the segment against the polygon built by get_sensor_points().
	 * The returned array stores the contact point and normal in that order.
	 *
	 * @param from Global-space segment start.
	 * @param to Global-space segment end.
	 * @return The global-space contact point followed by the outward unit
	 *         surface normal, or @c std::nullopt when the segment misses.
	 */
	[[nodiscard]] virtual std::optional<PackedVector2Array> intersects_segment(const Vector2& from, const Vector2& to) const;

	[[nodiscard]] virtual bool intersects_aabb(const Rect2& aabb) const;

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
	 * @brief Casts one segment against this actor's collision box.
	 *
	 * Reports a hit naming this actor when @p mask overlaps collision_layer
	 * and the segment crosses the actor's collision shape; the crossing point
	 * and outward surface normal become the hit result.
	 *
	 * @param from Global-space start of the segment.
	 * @param to Global-space end of the segment.
	 * @param mask Collision layers the query is interested in.
	 * @return A hit result naming this actor, or an empty Ref when the
	 *         segment misses or the layer does not match.
	 */
	[[nodiscard]] virtual Ref<FHitResult> hit_segment(const Vector2& from, const Vector2& to, uint32_t mask) const;

	[[nodiscard]] virtual bool detect_aabb(const Rect2& aabb, uint32_t mask) const;

	/** @brief Sets the 2D physics layers this actor sits on. */
	void set_collision_layer(uint32_t layer) { collision_layer = layer; }
	/** @brief Returns the 2D physics layers this actor sits on. */
	[[nodiscard]] uint32_t get_collision_layer() const { return collision_layer; }

	/** @brief Sets the 2D physics layers this actor's own queries look for. */
	void set_collision_mask(uint32_t mask) { collision_mask = mask; }
	/** @brief Returns the 2D physics layers this actor's own queries look for. */
	[[nodiscard]] uint32_t get_collision_mask() const { return collision_mask; }

	/**
	 * @brief Advances the missed-step counter for all active solid contacts.
	 *
	 * Call once at the start of a movement physics step before any collision
	 * sweeps run, paired with record_collisions() and try_end_collisions().
	 */
	void begin_collision_step();

	/**
	 * @brief Records solid contacts hit during a movement sweep.
	 *
	 * Inserts newly contacted colliders into colliding_colliders and emits
	 * @c actor_collision_begun on each of them; resets the missed-step counter
	 * to 0 for already-tracked contacts.
	 *
	 * @param actor Moving actor passed as the signal argument.
	 * @param contacts Colliders hit at the earliest contact time of the sweep.
	 */
	void record_collisions(FActor* actor, const TypedArray<FCollider>& contacts);

	/**
	 * @brief Ends active solid contacts that have missed more than one step.
	 *
	 * Call at the end of a movement physics step after all sweeps complete.
	 * Emits @c actor_collision_ended on every tracked collider whose counter
	 * exceeded 1 (tolerating a single zero-length sweep after velocity
	 * projection) and removes it from colliding_colliders.
	 *
	 * @param actor Moving actor passed as the signal argument.
	 */
	void try_end_collisions(FActor* actor);

	/**
	 * @brief Updates area overlaps for @p rect and emits enter/exit signals.
	 *
	 * Queries FPhysicsWorld::detect_all() against @c collision_mask, emits
	 * @c on_actor_entered on newly overlapped query colliders, and emits
	 * @c on_actor_exited on previously overlapped ones no longer intersecting
	 * @p rect.
	 *
	 * @param actor Actor passed as the signal argument.
	 * @param rect Global-space bounding rectangle to test for overlaps.
	 */
	void try_enter_areas(FActor* actor, const Rect2& rect);

	void emit_actor_entered_signal(FActor* actor, bool is_entered);

	/**
	 * @brief Emits @c actor_collision_begun or @c actor_collision_ended for @p actor.
	 *
	 * @param actor Actor involved in the collision.
	 * @param is_begun @c true to emit @c actor_collision_begun, @c false for @c actor_collision_ended.
	 */
	void emit_actor_collision_signal(FActor* actor, bool is_begun);
};

}	 // namespace fragile::framework::physics

VARIANT_ENUM_CAST(fragile::framework::physics::FCollider::CollisionMode);

#endif	// __FRAGILE_COLLIDER_H__
