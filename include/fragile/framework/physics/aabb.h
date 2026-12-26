#ifndef __FRAGILE_AABB_H__
#define __FRAGILE_AABB_H__

#include "fragile/framework/physics/shape_collider.h"

#include <optional>

namespace fragile::framework::physics {

/**
 * @brief Axis-aligned box collider supporting both solid blocking and area queries.
 *
 * Holds one RectangleShape2D, participates in solid actor-to-actor collision
 * (@c on_actor_collision_started / @c on_actor_collision_ended) as well as
 * rectangular trigger queries (@c on_actor_entered / @c on_actor_exited), and
 * draws its bounding rect in the editor or when collision debugging is enabled.
 */
class FAABB : public FShapeCollider {
	GDCLASS(FAABB, FShapeCollider);

protected:
	static void _bind_methods();

	[[nodiscard]] StringName get_shape_class_name() const override;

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
	[[nodiscard]] std::optional<PackedVector2Array> intersects_segment(const Vector2& from, const Vector2& to) const;

	[[nodiscard]] std::optional<PackedVector2Array> sweep_aabb_shape(const Rect2& aabb, const Vector2& delta) const;

	[[nodiscard]] bool intersects_aabb(const Rect2& aabb) const override;

public:
	/**
	 * @brief Sweeps a point from @p from by @p delta against an axis-aligned rectangle.
	 *
	 * Uses the strict slab method so grazing tangential motion along an edge
	 * does not report a false hit while pushing into a flush face does.
	 *
	 * @return The contact point followed by the outward unit surface normal,
	 *         or @c std::nullopt when the sweep misses.
	 */
	[[nodiscard]] static std::optional<PackedVector2Array> sweep_point_against_rect(const Vector2& from, const Vector2& delta, const Rect2& rect);

	[[nodiscard]] Ref<FHitResult> hit_segment(const Vector2& from, const Vector2& to, uint32_t mask) const override;

	[[nodiscard]] Ref<FHitResult> sweep_aabb(const Rect2& aabb, const Vector2& delta, uint32_t mask) const override;

	[[nodiscard]] bool emits_collision_signals() const override { return true; }

	[[nodiscard]] bool is_within_contact_tolerance(const Rect2& aabb, float margin) const override;

	void emit_actor_collision_signal(FActor* actor, bool is_started) override;

	/**
	 * @brief Returns the four corners of the box in global space.
	 *
	 * Places the shape's rect at the collider's global position and returns its
	 * corners ordered top-left, top-right, bottom-right, bottom-left. Returns
	 * an empty array when no shape is set.
	 */
	[[nodiscard]] PackedVector2Array get_sensor_points() const;

	/**
	 * @brief Returns the four corners of the box placed at @p global_pos.
	 *
	 * Like get_sensor_points(), but anchors the shape's rect at the given
	 * position instead of the collider's - used to probe a predicted position
	 * before moving there. Returns an empty array when no shape is set.
	 *
	 * @param global_pos Global-space position to place the rect at.
	 */
	[[nodiscard]] PackedVector2Array get_sensor_points(const Vector2& global_pos) const;

	void _draw() override;

	[[nodiscard]] Rect2 get_rect() const;
};

}	 // namespace fragile::framework::physics

#endif	// __FRAGILE_AABB_H__
