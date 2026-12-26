#ifndef __FRAGILE_AABB_H__
#define __FRAGILE_AABB_H__

#include "fragile/framework/physics/shape_collider.h"

namespace fragile::framework::physics {

/**
 * @brief Debug actor that visualizes a shape as an axis-aligned box.
 *
 * Holds one RectangleShape2D and draws its bounding rect as a filled
 * rectangle offset by the actor's position - only in the editor or while the
 * scene tree reports collision debugging, so the box is a development aid
 * rather than game rendering. Shape edits repaint the box automatically:
 * the shape's "changed" signal is wired to queue_redraw().
 *
 * FCharacter creates one named "Box" at ready as the standard slot for a
 * character's collision bounds; assign its shape in the scene to show them.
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
	[[nodiscard]] std::optional<PackedVector2Array> intersects_segment(const Vector2& from, const Vector2& to) const override;

	[[nodiscard]] std::optional<PackedVector2Array> sweep_aabb_shape(const Rect2& aabb, const Vector2& delta) const override;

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
	/**
	 * @brief Returns the four corners of the box in global space.
	 *
	 * Places the shape's rect at the parent FActor's global position and
	 * returns its corners ordered top-left, top-right, bottom-right,
	 * bottom-left. Returns an empty array when no shape is set or the
	 * parent is not an FActor.
	 */
	[[nodiscard]] PackedVector2Array get_sensor_points() const;

	/**
	 * @brief Returns the four corners of the box placed at @p global_pos.
	 *
	 * Like get_sensor_points(), but anchors the shape's rect at the given
	 * position instead of the parent actor's - used to probe a predicted
	 * position before moving there. Returns an empty array when no shape
	 * is set.
	 *
	 * @param global_pos Global-space position to place the rect at.
	 */
	[[nodiscard]] PackedVector2Array get_sensor_points(const Vector2& global_pos) const;

	void _draw() override;

	[[nodiscard]] Rect2 get_rect() const;
};

}	 // namespace fragile::framework::physics

#endif	// __FRAGILE_AABB_H__
