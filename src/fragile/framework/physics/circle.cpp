#include "fragile/framework/physics/circle.h"

#include "fragile/utils/editor.h"

#include <godot_cpp/classes/circle_shape2d.hpp>
#include <godot_cpp/classes/geometry2d.hpp>

namespace fragile::framework::physics {

void FCircle::_bind_methods() {
}

StringName FCircle::get_shape_class_name() const {
	return "CircleShape2D";
}

std::optional<PackedVector2Array> FCircle::intersects_segment(const Vector2& from, const Vector2& to) const {
	if (!shape.is_null() && shape.is_valid()) {
		const auto* circle = cast_to<CircleShape2D>(shape.ptr());
		const auto center = get_global_position();
		if (const Variant result = Geometry2D::get_singleton()->segment_intersects_circle(from, to, center, circle->get_radius());
						result.get_type() == Variant::FLOAT) {
			// segment_intersects_circle returns the position on the segment as a
			// number in [0, 1], or -1.0 when the segment misses the circle.
			if (const real_t t = result; t >= 0.0) {
				const auto hit_point = from + (to - from) * t;
				return PackedVector2Array{ hit_point, (hit_point - center).normalized() };
			}
		}
	}
	return std::nullopt;
}

std::optional<PackedVector2Array> FCircle::sweep_aabb_shape(const Rect2& aabb, const Vector2& delta) const {
	if (shape.is_null() || !shape.is_valid() || delta.is_zero_approx()) {
		return std::nullopt;
	}

	const auto* circle = cast_to<CircleShape2D>(shape.ptr());
	if (circle == nullptr) {
		return std::nullopt;
	}

	const float radius = circle->get_radius();
	const Vector2 center = get_global_position();
	const Vector2 half_extents = aabb.size * 0.5f;
	const Vector2 from = aabb.get_center();
	const Vector2 to = from + delta;
	const float length = delta.length();
	constexpr float EPS = 1e-4f;
	if (length <= EPS) {
		return std::nullopt;
	}
	const Vector2 dir = delta / length;
	auto* geom = Geometry2D::get_singleton();

	bool found = false;
	float best_t = 0.0f;
	Vector2 best_normal;
	auto consider_hit = [&](float t, const Vector2& normal) {
		if (normal.dot(dir) >= -EPS) {
			return;
		}
		if (!found || t < best_t - EPS || (Math::abs(t - best_t) <= EPS && normal.dot(dir) < best_normal.dot(dir))) {
			found = true;
			best_t = t;
			best_normal = normal;
		}
	};

	const struct Edge {
		Vector2 a;
		Vector2 b;
		Vector2 normal;
	} edges[4] = {
		{ Vector2{ center.x - half_extents.x, center.y - half_extents.y - radius }, Vector2{ center.x + half_extents.x, center.y - half_extents.y - radius }, Vector2{ 0.0f, -1.0f } },
		{ Vector2{ center.x + half_extents.x + radius, center.y - half_extents.y }, Vector2{ center.x + half_extents.x + radius, center.y + half_extents.y }, Vector2{ 1.0f, 0.0f } },
		{ Vector2{ center.x - half_extents.x, center.y + half_extents.y + radius }, Vector2{ center.x + half_extents.x, center.y + half_extents.y + radius }, Vector2{ 0.0f, 1.0f } },
		{ Vector2{ center.x - half_extents.x - radius, center.y - half_extents.y }, Vector2{ center.x - half_extents.x - radius, center.y + half_extents.y }, Vector2{ -1.0f, 0.0f } },
	};

	for (const auto& edge : edges) {
		if (const Variant hit = geom->segment_intersects_segment(from, to, edge.a, edge.b); hit.get_type() != Variant::NIL) {
			const Vector2 p = hit;
			const float t = Math::clamp((p - from).dot(dir) / length, 0.0f, 1.0f);
			consider_hit(t, edge.normal);
		}
	}

	const Vector2 corners[4] = {
		Vector2{ center.x - half_extents.x, center.y - half_extents.y },
		Vector2{ center.x + half_extents.x, center.y - half_extents.y },
		Vector2{ center.x + half_extents.x, center.y + half_extents.y },
		Vector2{ center.x - half_extents.x, center.y + half_extents.y },
	};

	for (const Vector2& corner : corners) {
		if (const Variant result = geom->segment_intersects_circle(from, to, corner, radius); result.get_type() == Variant::FLOAT) {
			if (const float t = result; t >= 0.0f) {
				const Vector2 p = from + delta * t;
				if (const Vector2 offset = p - corner; !offset.is_zero_approx()) {
					consider_hit(t, offset.normalized());
				}
			}
		}
	}

	if (!found) {
		return std::nullopt;
	}
	return PackedVector2Array{ from + delta * best_t, best_normal };
}

bool FCircle::intersects_aabb(const Rect2& aabb) const {
	const auto& center = get_global_position();
	const auto& closest = center.clamp(aabb.position, aabb.position + aabb.size);
	const auto* circle = cast_to<CircleShape2D>(shape.ptr());
	return closest.distance_squared_to(center) < circle->get_radius() * circle->get_radius();
}

void FCircle::_draw() {
	if (const auto* tree = get_tree(); (!utils::is_in_editor() && !tree->is_debugging_collisions_hint()) || !shape.is_valid()) {
		return;
	}

	const auto* circle = cast_to<CircleShape2D>(shape.ptr());
	draw_circle(get_position(), circle->get_radius(), debug_color);
}

}	 // namespace fragile::framework::physics
