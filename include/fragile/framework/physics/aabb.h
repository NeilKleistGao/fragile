#ifndef __FRAGILE_AABB_H__
#define __FRAGILE_AABB_H__

#include "../actor.h"
#include "../component.h"

#include <godot_cpp/classes/shape2d.hpp>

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
class FAABB : public FComponent {
	GDCLASS(FAABB, FComponent);

private:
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

	/**
	 * @brief Connects the shape's "changed" signal to queue_redraw().
	 *
	 * A no-op when no shape is set, and never stacks duplicate connections
	 * for a shape that is already subscribed.
	 */
	void listen_to_shape_change();

protected:
	static void _bind_methods();

public:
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

	void _draw() override;

	void _notification(int p_what);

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

	/**
	 * @brief Reports whether @p point lies inside the box.
	 *
	 * Tests the point against the polygon built by get_sensor_points();
	 * answers @c false when no shape is set or the parent is not an FActor.
	 *
	 * @param point Global-space point to test.
	 * @return @c true when the point is inside the box, @c false otherwise.
	 */
	[[nodiscard]] bool contains(const Vector2& point) const;

	/**
	 * @brief Reports whether the segment from @p from to @p to crosses the box.
	 *
	 * Tests the segment against the polygon built by get_sensor_points(), the
	 * same geometry contains() uses, so point and segment queries agree. The
	 * crossing point is reported in global space through @p r_point.
	 *
	 * @param from Global-space segment start.
	 * @param to Global-space segment end.
	 * @param r_point Receives the global-space crossing point; may be @c nullptr.
	 * @return @c true when the segment crosses the box, @c false otherwise.
	 */
	[[nodiscard]] bool intersects_segment(const Vector2& from, const Vector2& to, Vector2* r_point = nullptr) const;
};

}	 // namespace fragile::framework::physics

#endif	// __FRAGILE_AABB_H__
