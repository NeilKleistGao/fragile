#ifndef __FRAGILE_COLLIDER_H__
#define __FRAGILE_COLLIDER_H__

#include "fragile/framework/actor.h"
#include "fragile/framework/component.h"
#include "fragile/framework/physics/hit_result.h"

#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/templates/vector.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace fragile::framework::physics {

/**
 * @brief Abstract base component for all physics colliders.
 *
 * Manages registration with FPhysicsWorld, collision mode/layer/mask filtering,
 * and dynamic contact / area-overlap tracking. Concrete geometry and signals
 * live in FAABB (solid blocking + area detection), FCircle (area detection
 * only), and FTileCollider (static solid blocking only).
 */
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
	 * @brief 2D physics layers this collider sits on, as a bit mask.
	 *
	 * Assigned through the @c collision_layer property (a physics-layer
	 * picker). A segment, sweep, or area query only reports this collider when
	 * its mask overlaps these layers.
	 */
	uint32_t collision_layer{ 0 };

	/**
	 * @brief 2D physics layers this collider's own queries look for, as a bit mask.
	 *
	 * Assigned through the @c collision_mask property (a physics-layer
	 * picker). Movement components test their collision probes against these
	 * layers (e.g. FTopDownMovementComponent through FPhysicsWorld::sweep_aabb()).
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
	 * @brief Instance IDs of dynamic solid colliders currently in contact with this collider.
	 *
	 * Values are reset to @c false by begin_collision_step() and marked @c true
	 * by record_collisions(). In try_end_collisions(), entries not re-hit by a
	 * sweep stay active while the partner remains within the pixel-snap contact
	 * tolerance; once separated (or collision is disabled), @c on_actor_collision_ended
	 * is emitted on both colliders and the pair is removed.
	 */
	HashMap<uint64_t, bool> colliding_colliders{};

protected:
	static void _bind_methods();

public:
	void set_collision_mode(CollisionMode mode) { collision_mode = mode; }
	[[nodiscard]] CollisionMode get_collision_mode() const { return collision_mode; }

	void _notification(int p_what);

	/**
	 * @brief Casts one segment against this collider, returning the closest hit.
	 *
	 * @param from Global-space start of the segment.
	 * @param to Global-space end of the segment.
	 * @param mask Collision layers the query is interested in.
	 * @return The closest hit result, or an empty Ref when the segment misses
	 *         or the layer/mode does not match.
	 */
	[[nodiscard]] virtual Ref<FHitResult> hit_segment(const Vector2& from, const Vector2& to, uint32_t mask) const;

	/**
	 * @brief Sweeps an axis-aligned rectangle by @p delta against this collider.
	 *
	 * The returned hit point stores the global-space center of @p aabb at the
	 * earliest contact time, along with the outward unit surface normal.
	 *
	 * @param aabb Global-space starting rectangle to sweep.
	 * @param delta Global-space displacement vector of the sweep.
	 * @param mask Collision layers the query is interested in.
	 * @return The earliest hit result, or an empty Ref when the sweep misses
	 *         or the layer/mode does not match.
	 */
	[[nodiscard]] virtual Ref<FHitResult> sweep_aabb(const Rect2& aabb, const Vector2& delta, uint32_t mask) const;

	/**
	 * @brief Reports whether @p aabb overlaps this collider on @p mask.
	 */
	[[nodiscard]] virtual bool detect_aabb(const Rect2& aabb, uint32_t mask) const;

	/**
	 * @brief Reports whether solid contacts with this collider participate in
	 *        collision start/end signal tracking.
	 *
	 * Static blocking colliders such as FTileCollider return @c false; dynamic
	 * solid colliders (FAABB) return @c true.
	 */
	[[nodiscard]] virtual bool emits_collision_signals() const { return false; }

	/**
	 * @brief Reports whether this collider's solid bounds remain within @p margin
	 *        pixels of @p aabb.
	 *
	 * Used by try_end_collisions() so sub-pixel rollbacks from whole-pixel
	 * snapping and velocity zeroing do not prematurely end an active contact.
	 */
	[[nodiscard]] virtual bool is_within_contact_tolerance(const Rect2& aabb, float margin) const;

	/** @brief Sets the 2D physics layers this collider sits on. */
	void set_collision_layer(uint32_t layer) { collision_layer = layer; }
	/** @brief Returns the 2D physics layers this collider sits on. */
	[[nodiscard]] uint32_t get_collision_layer() const { return collision_layer; }

	/** @brief Sets the 2D physics layers this collider's own queries look for. */
	void set_collision_mask(uint32_t mask) { collision_mask = mask; }
	/** @brief Returns the 2D physics layers this collider's own queries look for. */
	[[nodiscard]] uint32_t get_collision_mask() const { return collision_mask; }

	/**
	 * @brief Marks all currently tracked solid contacts as not yet hit this step.
	 *
	 * Call once at the start of a movement physics step before any collision
	 * sweeps run, paired with record_collisions() and try_end_collisions().
	 */
	void begin_collision_step();

	/**
	 * @brief Records dynamic solid contacts hit during a movement sweep.
	 *
	 * Ignores colliders whose emits_collision_signals() returns @c false (such
	 * as static FTileCollider). Inserts newly contacted colliders into
	 * colliding_colliders and emits @c on_actor_collision_started on both
	 * colliders (deduplicated when the partner already tracks the reverse pair).
	 *
	 * @param actor Moving actor passed as the signal argument to hit targets.
	 * @param contacts Hit results recorded at the earliest contact time of the sweep.
	 */
	void record_collisions(FActor* actor, const TypedArray<FHitResult>& contacts);

	/**
	 * @brief Ends active solid contacts that are no longer touching @p self_rect.
	 *
	 * Call at the end of a movement physics step after all sweeps complete.
	 * Any tracked contact not re-hit this step is kept while the partner is
	 * still active, solid, matching the mask, and within the 1-pixel snap
	 * tolerance; otherwise both sides of the pair are removed and
	 * @c on_actor_collision_ended is emitted on both colliders.
	 *
	 * @param actor Moving actor passed as the signal argument to hit targets.
	 * @param self_rect Global-space bounding rectangle of this collider after movement.
	 */
	void try_end_collisions(FActor* actor, const Rect2& self_rect);

	/**
	 * @brief Updates area overlaps for @p rect and emits enter/exit signals.
	 *
	 * Queries FPhysicsWorld::detect_all() against @c collision_mask, emits
	 * @c on_actor_entered on newly overlapped query targets, and emits
	 * @c on_actor_exited on previously overlapped ones no longer intersecting
	 * @p rect.
	 *
	 * @param actor Actor passed as the signal argument.
	 * @param rect Global-space bounding rectangle to test for overlaps.
	 */
	void try_enter_areas(FActor* actor, const Rect2& rect);

	/**
	 * @brief Emits @c on_actor_entered or @c on_actor_exited for @p actor.
	 *
	 * @param actor Actor involved in the overlap.
	 * @param is_entered @c true for enter, @c false for exit.
	 */
	virtual void emit_actor_entered_signal(FActor* actor, bool is_entered);

	/**
	 * @brief Emits @c on_actor_collision_started or @c on_actor_collision_ended for @p actor.
	 *
	 * @param actor Actor involved in the collision.
	 * @param is_started @c true for collision started, @c false for collision ended.
	 */
	virtual void emit_actor_collision_signal(FActor* actor, bool is_started);
};

}	 // namespace fragile::framework::physics

VARIANT_ENUM_CAST(fragile::framework::physics::FCollider::CollisionMode);

#endif	// __FRAGILE_COLLIDER_H__
