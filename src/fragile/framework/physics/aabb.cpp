#include "fragile/framework/physics/aabb.h"

#include "fragile/framework/actor.h"
#include "fragile/utils/editor.h"

#include <godot_cpp/classes/geometry2d.hpp>
#include <limits>

namespace fragile::framework::physics {

void FAABB::_bind_methods() {
	ADD_SIGNAL(MethodInfo("on_actor_collision_started", PropertyInfo(Variant::OBJECT, "actor", PROPERTY_HINT_NODE_TYPE, "FActor", PROPERTY_USAGE_DEFAULT, "FActor")));
	ADD_SIGNAL(MethodInfo("on_actor_collision_ended", PropertyInfo(Variant::OBJECT, "actor", PROPERTY_HINT_NODE_TYPE, "FActor", PROPERTY_USAGE_DEFAULT, "FActor")));
}

StringName FAABB::get_shape_class_name() const {
	return "RectangleShape2D";
}

PackedVector2Array FAABB::get_sensor_points() const {
	return get_sensor_points(get_global_position());
}

PackedVector2Array FAABB::get_sensor_points(const Vector2& global_pos) const {
	PackedVector2Array result;
	if (!shape.is_null() && shape.is_valid()) {
		const auto& rect = shape->get_rect();
		const auto& pos = rect.position + global_pos;
		const auto& size = rect.size;
		result.append(Vector2{ pos.x, pos.y });
		result.append(Vector2{ pos.x + size.x, pos.y });
		result.append(Vector2{ pos.x + size.x, pos.y + size.y });
		result.append(Vector2{ pos.x, pos.y + size.y });
	}
	return result;
}
void FAABB::_draw() {
	if (const auto* tree = get_tree(); (!utils::is_in_editor() && !tree->is_debugging_collisions_hint()) || !shape.is_valid()) {
		return;
	}

	auto rect = shape->get_rect();
	rect.position += get_position();
	draw_rect(rect, debug_color, true);
}

Rect2 FAABB::get_rect() const {
	if (shape.is_null() || !shape.is_valid()) {
		return {};
	}

	auto rect = shape->get_rect();
	rect.position += get_global_position();
	return rect;
}

std::optional<PackedVector2Array> FAABB::intersects_segment(const Vector2& from, const Vector2& to) const {
	if (shape.is_null() || !shape.is_valid()) {
		return std::nullopt;
	}

	const auto& rect = get_sensor_points();
	bool found = false;
	float closest = 0.0f;
	Vector2 closest_point;
	Vector2 closest_normal;
	const auto direction = to - from;
	for (int i = 0; i < rect.size(); ++i) {
		const auto edge_start = rect[i];
		const auto edge_end = rect[(i + 1) % rect.size()];
		if (const auto hit = Geometry2D::get_singleton()->segment_intersects_segment(from, to, edge_start, edge_end); hit.get_type() != Variant::NIL) {
			const Vector2 candidate = hit;
			const float distance = (candidate - from).length_squared();
			if (const auto candidate_normal = (edge_end - edge_start).orthogonal().normalized(); !found || distance < closest || (Math::is_equal_approx(distance, closest) && candidate_normal.dot(direction) < closest_normal.dot(direction))) {
				found = true;
				closest = distance;
				closest_point = candidate;
				closest_normal = candidate_normal;
			}
		}
	}

	if (!found) {
		return std::nullopt;
	}
	return PackedVector2Array{ closest_point, closest_normal };
}

std::optional<PackedVector2Array> FAABB::sweep_point_against_rect(const Vector2& from, const Vector2& delta, const Rect2& rect) {
	constexpr float EPS = 1e-4f;
	if (Math::abs(delta.x) <= EPS && Math::abs(delta.y) <= EPS) {
		return std::nullopt;
	}

	const Vector2 min_p = rect.position;
	const Vector2 max_p = rect.get_end();

	float tx_enter = -std::numeric_limits<float>::infinity();
	float tx_exit = std::numeric_limits<float>::infinity();
	float nx = 0.0f;
	if (Math::abs(delta.x) <= EPS) {
		if (from.x <= min_p.x + EPS || from.x >= max_p.x - EPS) {
			return std::nullopt;
		}
	}
	else {
		const float inv_dx = 1.0f / delta.x;
		const float t1 = (min_p.x - from.x) * inv_dx;
		const float t2 = (max_p.x - from.x) * inv_dx;
		tx_enter = Math::min(t1, t2);
		tx_exit = Math::max(t1, t2);
		nx = delta.x > 0.0f ? -1.0f : 1.0f;
	}

	float ty_enter = -std::numeric_limits<float>::infinity();
	float ty_exit = std::numeric_limits<float>::infinity();
	float ny = 0.0f;
	if (Math::abs(delta.y) <= EPS) {
		if (from.y <= min_p.y + EPS || from.y >= max_p.y - EPS) {
			return std::nullopt;
		}
	}
	else {
		const float inv_dy = 1.0f / delta.y;
		const float t1 = (min_p.y - from.y) * inv_dy;
		const float t2 = (max_p.y - from.y) * inv_dy;
		ty_enter = Math::min(t1, t2);
		ty_exit = Math::max(t1, t2);
		ny = delta.y > 0.0f ? -1.0f : 1.0f;
	}

	const float t_enter = Math::max(tx_enter, ty_enter);
	const float t_exit = Math::min(tx_exit, ty_exit);
	if (t_enter >= t_exit - EPS || t_enter < -EPS || t_enter > 1.0f + EPS) {
		return std::nullopt;
	}

	const float t = Math::clamp(t_enter, 0.0f, 1.0f);
	Vector2 normal;
	if (tx_enter > ty_enter + EPS) {
		normal = Vector2{ nx, 0.0f };
	}
	else if (ty_enter > tx_enter + EPS) {
		normal = Vector2{ 0.0f, ny };
	}
	else {
		normal = Vector2{ nx, ny }.normalized();
	}

	return PackedVector2Array{ from + delta * t, normal };
}

std::optional<PackedVector2Array> FAABB::sweep_aabb_shape(const Rect2& aabb, const Vector2& delta) const {
	if (shape.is_null() || !shape.is_valid()) {
		return std::nullopt;
	}

	const Vector2 half_extents = aabb.size * 0.5f;
	Rect2 expanded = get_rect();
	expanded.position -= half_extents;
	expanded.size += half_extents * 2.0f;
	return sweep_point_against_rect(aabb.get_center(), delta, expanded);
}

Ref<FHitResult> FAABB::hit_segment(const Vector2& from, const Vector2& to, uint32_t mask) const {
	Ref<FHitResult> res;
	if ((mask & get_collision_layer()) && (get_collision_mode() & COLLISION_ONLY)) {
		if (const auto contact = intersects_segment(from, to); contact.has_value()) {
			res.instantiate();
			res->set_hit_collider(const_cast<FAABB*>(this));
			res->set_hit_point((*contact)[0]);
			res->set_hit_normal((*contact)[1]);
		}
	}
	return res;
}

Ref<FHitResult> FAABB::sweep_aabb(const Rect2& aabb, const Vector2& delta, uint32_t mask) const {
	Ref<FHitResult> res;
	if ((mask & get_collision_layer()) && (get_collision_mode() & COLLISION_ONLY)) {
		if (const auto contact = sweep_aabb_shape(aabb, delta); contact.has_value()) {
			res.instantiate();
			res->set_hit_collider(const_cast<FAABB*>(this));
			res->set_hit_point((*contact)[0]);
			res->set_hit_normal((*contact)[1]);
		}
	}
	return res;
}

bool FAABB::is_within_contact_tolerance(const Rect2& aabb, float margin) const {
	if (shape.is_null() || !shape.is_valid()) {
		return false;
	}
	return get_rect().grow(margin).intersects(aabb);
}

void FAABB::emit_actor_collision_signal(FActor* actor, bool is_started) {
	emit_signal(is_started ? StringName{ "on_actor_collision_started" } : StringName{ "on_actor_collision_ended" }, actor);
}

bool FAABB::intersects_aabb(const Rect2& aabb) const {
	if (shape.is_null() || !shape.is_valid()) {
		return false;
	}
	return get_rect().intersects(aabb);
}

}	 // namespace fragile::framework::physics
