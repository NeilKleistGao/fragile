#ifndef __FRAGILE_COLLIDER_H__
#define __FRAGILE_COLLIDER_H__

#include "fragile/framework/actor.h"
#include "fragile/framework/component.h"
#include "fragile/framework/physics/hit_result.h"

#include <godot_cpp/classes/tile_map_layer.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/templates/vector.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace fragile::framework::physics {

class FCollider;

/**
 * @brief One overlap entry returned by area queries.
 *
 * For shape colliders @c layer is @c nullptr; for FTileCollider it identifies
 * the specific TileMapLayer whose tile polygon overlapped the query rectangle.
 */
struct OverlapResult {
	FCollider* collider{ nullptr };
	TileMapLayer* layer{ nullptr };
};

/**
 * @brief Abstract base component for all physics colliders.
 *
 * Manages registration with FPhysicsWorld, collision mode/layer/mask filtering,
 * and per-(collider, layer) contact and area-overlap tracking. Concrete
 * geometry and signals live in FShapeCollider (single-shape colliders) and
 * FTileCollider (multi-layer tile maps).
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
	struct ContactKey {
		uint64_t collider_id{ 0 };
		uint64_t layer_id{ 0 };

		bool operator==(const ContactKey& other) const {
			return collider_id == other.collider_id && layer_id == other.layer_id;
		}
	};

	struct ContactKeyHasher {
		static uint32_t hash(const ContactKey& key) {
			const uint32_t h1 = hash_one_uint64(key.collider_id);
			const uint32_t h2 = hash_one_uint64(key.layer_id);
			return hash_one_uint64((static_cast<uint64_t>(h1) << 32) | h2);
		}
	};

	CollisionMode collision_mode{ COLLISION_ONLY };

	/**
	 * @brief 2D physics layers this collider sits on, as a bit mask.
	 *
	 * Assigned through the @c collision_layer property (a physics-layer
	 * picker). A segment or area query only reports this collider when its mask
	 * overlaps these layers.
	 */
	uint32_t collision_layer{ 0 };

	/**
	 * @brief 2D physics layers this collider's own queries look for, as a bit mask.
	 *
	 * Assigned through the @c collision_mask property (a physics-layer
	 * picker). Movement components test their collision probes against these
	 * layers (e.g. FTopDownMovementComponent through FPhysicsWorld::hit_all()).
	 */
	uint32_t collision_mask{ 0 };

	/**
	 * @brief (collider, layer) keys of query colliders currently overlapped by this collider.
	 *
	 * Values are reset to @c false at the start of try_enter_areas() and marked
	 * @c true for every area still overlapping; entries remaining @c false emit
	 * @c on_actor_exited and are removed.
	 */
	HashMap<ContactKey, bool, ContactKeyHasher> entered_areas{};

	/**
	 * @brief (collider, layer) keys of solid colliders currently in contact with this collider.
	 *
	 * Each entry counts consecutive physics steps without a recorded contact
	 * (incremented by begin_collision_step() and reset to 0 by
	 * record_collisions()). A 1-step grace window absorbs the zero-length sweep
	 * after velocity projection while pushing against an obstacle; entries
	 * exceeding 1 emit @c actor_collision_ended and are removed by
	 * try_end_collisions().
	 */
	HashMap<ContactKey, uint32_t, ContactKeyHasher> colliding_colliders{};

	/**
	 * @brief Reports whether any active solid contact currently targets @p collider_id.
	 *
	 * Used to coalesce per-(collider, layer) contacts into a single collider-level
	 * contact on this collider: FShapeCollider signals do not carry a TileMapLayer,
	 * so touching multiple layers of the same FTileCollider should only emit one
	 * begun signal on the first layer and one ended signal after the last layer leaves.
	 */
	[[nodiscard]] bool has_collider_contact(uint64_t collider_id) const;

protected:
	static void _bind_methods();

public:
	void set_collision_mode(CollisionMode mode) { collision_mode = mode; }
	[[nodiscard]] CollisionMode get_collision_mode() const { return collision_mode; }

	void _notification(int p_what);

	/**
	 * @brief Casts one segment against this collider, returning all distinct hits.
	 *
	 * Single-shape colliders return at most one hit; multi-layer colliders
	 * (FTileCollider) return the closest hit per hit TileMapLayer so coincident
	 * layers are not dropped.
	 *
	 * @param from Global-space start of the segment.
	 * @param to Global-space end of the segment.
	 * @param mask Collision layers the query is interested in.
	 * @return All hit results, or an empty array when the segment misses or the
	 *         layer/mode does not match.
	 */
	[[nodiscard]] virtual TypedArray<FHitResult> hit_segment(const Vector2& from, const Vector2& to, uint32_t mask) const;

	/**
	 * @brief Sweeps an axis-aligned rectangle by @p delta against this collider.
	 *
	 * The returned hit points store the global-space center of @p aabb at the
	 * earliest contact time, along with the outward unit surface normal.
	 *
	 * @param aabb Global-space starting rectangle to sweep.
	 * @param delta Global-space displacement vector of the sweep.
	 * @param mask Collision layers the query is interested in.
	 * @return All hit results (at most one for shape colliders, or the closest
	 *         hit per TileMapLayer for FTileCollider).
	 */
	[[nodiscard]] virtual TypedArray<FHitResult> sweep_aabb(const Rect2& aabb, const Vector2& delta, uint32_t mask) const;

	/**
	 * @brief Returns all overlap entries intersecting @p aabb on @p mask.
	 *
	 * Single-shape colliders return at most one entry with @c layer == nullptr;
	 * multi-layer colliders return one entry per overlapped TileMapLayer.
	 */
	[[nodiscard]] virtual Vector<OverlapResult> detect_aabb(const Rect2& aabb, uint32_t mask) const;

	/** @brief Sets the 2D physics layers this collider sits on. */
	void set_collision_layer(uint32_t layer) { collision_layer = layer; }
	/** @brief Returns the 2D physics layers this collider sits on. */
	[[nodiscard]] uint32_t get_collision_layer() const { return collision_layer; }

	/** @brief Sets the 2D physics layers this collider's own queries look for. */
	void set_collision_mask(uint32_t mask) { collision_mask = mask; }
	/** @brief Returns the 2D physics layers this collider's own queries look for. */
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
	 * Inserts newly contacted (collider, layer) pairs into colliding_colliders
	 * and emits @c actor_collision_begun on both the target collider and this
	 * collider (deduplicated when the partner already tracks the reverse pair);
	 * resets the missed-step counter to 0 for already-tracked contacts.
	 *
	 * @param actor Moving actor passed as the signal argument to hit targets.
	 * @param contacts Hit results recorded at the earliest contact time of the sweep.
	 */
	void record_collisions(FActor* actor, const TypedArray<FHitResult>& contacts);

	/**
	 * @brief Ends active solid contacts that have missed more than one step.
	 *
	 * Call at the end of a movement physics step after all sweeps complete.
	 * Removes every tracked target whose counter exceeded 1 (tolerating a
	 * single zero-length sweep after velocity projection) and emits
	 * @c actor_collision_ended on both colliders unless the partner still
	 * actively tracks the reverse contact.
	 *
	 * @param actor Moving actor passed as the signal argument to hit targets.
	 */
	void try_end_collisions(FActor* actor);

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
	 * @param layer TileMapLayer on which the overlap occurred, or @c nullptr for shape colliders.
	 */
	virtual void emit_actor_entered_signal(FActor* actor, bool is_entered, TileMapLayer* layer = nullptr);

	/**
	 * @brief Emits @c actor_collision_begun or @c actor_collision_ended for @p actor.
	 *
	 * @param actor Actor involved in the collision.
	 * @param is_begun @c true for collision begun, @c false for collision ended.
	 * @param layer TileMapLayer on which the collision occurred, or @c nullptr for shape colliders.
	 */
	virtual void emit_actor_collision_signal(FActor* actor, bool is_begun, TileMapLayer* layer = nullptr);
};

}	 // namespace fragile::framework::physics

VARIANT_ENUM_CAST(fragile::framework::physics::FCollider::CollisionMode);

#endif	// __FRAGILE_COLLIDER_H__
