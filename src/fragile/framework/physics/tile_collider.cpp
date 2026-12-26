#include "fragile/framework/physics/tile_collider.h"

#include "fragile/framework/physics/aabb.h"
#include "fragile/utils/register_helper.h"

#include <godot_cpp/classes/geometry2d.hpp>
#include <godot_cpp/classes/tile_data.hpp>
#include <godot_cpp/classes/tile_map_layer.hpp>
#include <godot_cpp/classes/tile_set_atlas_source.hpp>

namespace fragile::framework::physics {

uint32_t FTileCollider::get_tile_collision_layer(const Ref<TileSet>& set, const TileData* data) {
	if (set.is_null() || data == nullptr) {
		return 0;
	}

	uint32_t res = 0;
	for (int i = 0; i < set->get_physics_layers_count(); ++i) {
		if (data->get_collision_polygons_count(i) > 0) {
			res |= set->get_physics_layer_collision_layer(i);
		}
	}

	return res;
}

PackedVector2Array FTileCollider::get_transformed_vertices(const PackedVector2Array& p_vertices, bool p_flip_h, bool p_flip_v, bool p_transpose, bool p_preserve_winding_order) {
	const Vector2* r = p_vertices.ptr();
	const int size = p_vertices.size();
	PackedVector2Array new_points;
	new_points.resize(size);
	Vector2* w = new_points.ptrw();
	const bool reverse_vertex_order = p_preserve_winding_order && ((p_flip_h != p_flip_v) != p_transpose);
	for (int i = 0; i < size; i++) {
		Vector2 v;
		if (p_transpose) {
			v = Vector2(r[i].y, r[i].x);
		}
		else {
			v = r[i];
		}
		if (p_flip_h) {
			v.x *= -1;
		}
		if (p_flip_v) {
			v.y *= -1;
		}
		w[reverse_vertex_order ? (size - 1 - i) : i] = v;
	}
	return new_points;
}

bool FTileCollider::intersect_polygon(const Rect2& rect, const PackedVector2Array& polygon) {
	const int poly_size = polygon.size();
	if (poly_size < 3) {
		return false;
	}

	const Vector2 rect_min = rect.position;
	const Vector2 rect_max = rect.get_end();

	// Fast AABB rejection and direct vertex-in-rect hit check in one pass.
	Vector2 poly_min = polygon[0];
	Vector2 poly_max = polygon[0];
	for (int i = 0; i < poly_size; ++i) {
		const Vector2& p = polygon[i];
		if (p.x >= rect_min.x && p.x <= rect_max.x && p.y >= rect_min.y && p.y <= rect_max.y) {
			return true;
		}
		poly_min = poly_min.min(p);
		poly_max = poly_max.max(p);
	}

	if (rect_max.x < poly_min.x || poly_max.x < rect_min.x || rect_max.y < poly_min.y || poly_max.y < rect_min.y) {
		return false;
	}

	const Vector2 rect_corners[4] = {
		rect_min,
		Vector2{ rect_max.x, rect_min.y },
		rect_max,
		Vector2{ rect_min.x, rect_max.y },
	};

	auto* geom = Geometry2D::get_singleton();
	for (int i = 0; i < 4; ++i) {
		const Vector2& r0 = rect_corners[i];
		const Vector2& r1 = rect_corners[(i + 1) % 4];
		for (int j = 0; j < poly_size; ++j) {
			const Vector2& p0 = polygon[j];
			const Vector2& p1 = polygon[(j + 1) % poly_size];
			if (geom->segment_intersects_segment(r0, r1, p0, p1).get_type() != Variant::NIL) {
				return true;
			}
		}
	}

	// No polygon vertex is inside rect and no edges intersect: overlap iff rect lies completely inside polygon.
	return geom->is_point_in_polygon(rect_min, polygon);
}

void FTileCollider::_bind_methods() {
	ADD_NODE_PATH_PROPERTIES(FTileCollider, collision_layers, "layers");
	ADD_NODE_PATH_PROPERTIES(FTileCollider, query_layers, "layers");

	ADD_SIGNAL(MethodInfo("on_actor_entered",
					PropertyInfo(Variant::OBJECT, "actor", PROPERTY_HINT_NODE_TYPE, "FActor", PROPERTY_USAGE_DEFAULT, "FActor"),
					PropertyInfo(Variant::OBJECT, "layer", PROPERTY_HINT_NODE_TYPE, "TileMapLayer", PROPERTY_USAGE_DEFAULT, "TileMapLayer")));
	ADD_SIGNAL(MethodInfo("on_actor_exited",
					PropertyInfo(Variant::OBJECT, "actor", PROPERTY_HINT_NODE_TYPE, "FActor", PROPERTY_USAGE_DEFAULT, "FActor"),
					PropertyInfo(Variant::OBJECT, "layer", PROPERTY_HINT_NODE_TYPE, "TileMapLayer", PROPERTY_USAGE_DEFAULT, "TileMapLayer")));
	ADD_SIGNAL(MethodInfo("actor_collision_begun",
					PropertyInfo(Variant::OBJECT, "actor", PROPERTY_HINT_NODE_TYPE, "FActor", PROPERTY_USAGE_DEFAULT, "FActor"),
					PropertyInfo(Variant::OBJECT, "layer", PROPERTY_HINT_NODE_TYPE, "TileMapLayer", PROPERTY_USAGE_DEFAULT, "TileMapLayer")));
	ADD_SIGNAL(MethodInfo("actor_collision_ended",
					PropertyInfo(Variant::OBJECT, "actor", PROPERTY_HINT_NODE_TYPE, "FActor", PROPERTY_USAGE_DEFAULT, "FActor"),
					PropertyInfo(Variant::OBJECT, "layer", PROPERTY_HINT_NODE_TYPE, "TileMapLayer", PROPERTY_USAGE_DEFAULT, "TileMapLayer")));
}

Ref<FHitResult> FTileCollider::hit_segment_in_layer(const TileMapLayer& layer, const Vector2& from, const Vector2& to, uint32_t mask) const {
	Ref<FHitResult> res;
	const Ref<TileSet> tile_set = layer.get_tile_set();
	if (tile_set.is_null() || from.is_equal_approx(to)) {
		return res;
	}

	bool found = false;
	float closest = 0.0f;
	Vector2 closest_point;
	Vector2 closest_normal;
	const Vector2 segment_dir = (to - from).normalized();
	const Vector2 layer_from = layer.to_local(from);
	const Vector2 layer_to = layer.to_local(to);
	// Expand by a small epsilon so segments ending right on a cell boundary
	// still test the neighboring cell whose collision polygon touches that edge.
	constexpr float BOUNDARY_EPSILON = 0.01f;
	const Vector2 pad{ BOUNDARY_EPSILON, BOUNDARY_EPSILON };
	const auto min_coord = layer.local_to_map(layer_from.min(layer_to) - pad);
	const auto max_coord = layer.local_to_map(layer_from.max(layer_to) + pad);
	for (int x = Math::min(min_coord.x, max_coord.x); x <= Math::max(min_coord.x, max_coord.x); ++x) {
		for (int y = Math::min(min_coord.y, max_coord.y); y <= Math::max(min_coord.y, max_coord.y); ++y) {
			const auto coord = Vector2i{ x, y };
			if (const auto* data = layer.get_cell_tile_data(coord); data != nullptr && (get_tile_collision_layer(tile_set, data) & mask)) {
				// Per-cell transform flags, mirroring the engine's tile physics.
				const int alternative = layer.get_cell_alternative_tile(coord);
				const bool flip_h = (alternative & TileSetAtlasSource::TRANSFORM_FLIP_H) != 0;
				const bool flip_v = (alternative & TileSetAtlasSource::TRANSFORM_FLIP_V) != 0;
				const bool transpose = (alternative & TileSetAtlasSource::TRANSFORM_TRANSPOSE) != 0;
				const Vector2 cell_origin = layer.map_to_local(coord);
				const Vector2 local_from = layer_from - cell_origin;
				const Vector2 local_to = layer_to - cell_origin;
				for (int i = 0; i < tile_set->get_physics_layers_count(); ++i) {
					if (data->get_collision_polygons_count(i) == 0 || !(tile_set->get_physics_layer_collision_layer(i) & mask)) {
						continue;
					}

					for (int j = 0; j < data->get_collision_polygons_count(i); ++j) {
						const auto& raw = data->get_collision_polygon_points(i, j);
						if (raw.size() < 2) {
							continue;
						}
						const auto polygon = flip_h || flip_v || transpose ? get_transformed_vertices(raw, flip_h, flip_v, transpose) : raw;
						// Signed area x2 (shoelace): >0 means CCW vertex order, <0 means CW.
						// The engine does not guarantee a fixed winding order for tile collision
						// polygons, so this is needed to orient normals outward below.
						float winding = 0.0f;
						for (int k = 0; k < polygon.size(); ++k) {
							winding += polygon[k].cross(polygon[(k + 1) % polygon.size()]);
						}
						for (int k = 0; k < polygon.size(); ++k) {
							const Variant hit = Geometry2D::get_singleton()->segment_intersects_segment(local_from, local_to,
											polygon[k], polygon[(k + 1) % polygon.size()]);
							if (hit.get_type() == Variant::NIL) {
								continue;
							}

							const Vector2 local_pos = hit;
							const auto pos = layer.to_global(local_pos + cell_origin);
							auto normal = (polygon[(k + 1) % polygon.size()] - polygon[k]).orthogonal().normalized();
							if (winding < 0.0f) {
								normal = -normal;
							}
							normal = (layer.to_global(local_pos + normal + cell_origin) - pos).normalized();
							// Ignore exiting/grazing edges so they cannot mask a real
							// opposing wall edge further along the segment.
							if (normal.dot(segment_dir) >= -0.0001f) {
								continue;
							}
							if (const float distance = (pos - from).length_squared(); !found || distance < closest || (Math::is_equal_approx(distance, closest) && normal.dot(segment_dir) < closest_normal.dot(segment_dir))) {
								found = true;
								closest = distance;
								closest_point = pos;
								closest_normal = normal;
							}
						}
					}
				}
			}
		}
	}

	if (found) {
		res.instantiate();
		res->set_hit_collider(const_cast<FTileCollider*>(this));
		res->set_hit_layer(const_cast<TileMapLayer*>(&layer));
		res->set_hit_point(closest_point);
		res->set_hit_normal(closest_normal);
	}
	return res;
}

Ref<FHitResult> FTileCollider::sweep_aabb_in_layer(const TileMapLayer& layer, const Rect2& aabb, const Vector2& delta, uint32_t mask) const {
	Ref<FHitResult> res;
	const Ref<TileSet> tile_set = layer.get_tile_set();
	if (tile_set.is_null() || delta.is_zero_approx()) {
		return res;
	}

	const Vector2 start_p0 = layer.to_local(aabb.position);
	const Vector2 start_p1 = layer.to_local(aabb.get_end());
	const Vector2 local_start_min = start_p0.min(start_p1);
	const Vector2 local_start_max = start_p0.max(start_p1);
	const Vector2 local_size = local_start_max - local_start_min;

	const Vector2 end_p0 = layer.to_local(aabb.position + delta);
	const Vector2 end_p1 = layer.to_local(aabb.get_end() + delta);
	const Vector2 local_end_min = end_p0.min(end_p1);
	const Vector2 local_end_max = end_p0.max(end_p1);
	const Vector2 local_delta = local_end_min - local_start_min;
	const float local_len = local_delta.length();
	constexpr float EPS = 1e-4f;
	if (local_len <= EPS) {
		return res;
	}

	const Vector2 local_dir = local_delta / local_len;
	const Vector2 global_dir = delta.normalized();

	bool found = false;
	float best_t = 0.0f;
	Vector2 best_normal;
	auto consider_hit = [&](float t, const Vector2& normal) {
		if (normal.dot(global_dir) >= -EPS) {
			return;
		}
		if (!found || t < best_t - EPS || (Math::abs(t - best_t) <= EPS && normal.dot(global_dir) < best_normal.dot(global_dir))) {
			found = true;
			best_t = t;
			best_normal = normal;
		}
	};

	constexpr float BOUNDARY_EPSILON = 0.01f;
	const Vector2 pad{ BOUNDARY_EPSILON, BOUNDARY_EPSILON };
	const auto min_coord = layer.local_to_map(local_start_min.min(local_end_min) - pad);
	const auto max_coord = layer.local_to_map(local_start_max.max(local_end_max) + pad);
	auto* geom = Geometry2D::get_singleton();

	for (int x = Math::min(min_coord.x, max_coord.x); x <= Math::max(min_coord.x, max_coord.x); ++x) {
		for (int y = Math::min(min_coord.y, max_coord.y); y <= Math::max(min_coord.y, max_coord.y); ++y) {
			const auto coord = Vector2i{ x, y };
			if (const auto* data = layer.get_cell_tile_data(coord); data != nullptr && (get_tile_collision_layer(tile_set, data) & mask)) {
				const int alternative = layer.get_cell_alternative_tile(coord);
				const bool flip_h = (alternative & TileSetAtlasSource::TRANSFORM_FLIP_H) != 0;
				const bool flip_v = (alternative & TileSetAtlasSource::TRANSFORM_FLIP_V) != 0;
				const bool transpose = (alternative & TileSetAtlasSource::TRANSFORM_TRANSPOSE) != 0;
				const Vector2 cell_origin = layer.map_to_local(coord);
				const Rect2 cell_rect{ local_start_min - cell_origin, local_size };
				const Vector2 cell_corners[4] = {
					cell_rect.position,
					Vector2{ cell_rect.get_end().x, cell_rect.position.y },
					cell_rect.get_end(),
					Vector2{ cell_rect.position.x, cell_rect.get_end().y },
				};

				for (int i = 0; i < tile_set->get_physics_layers_count(); ++i) {
					if (data->get_collision_polygons_count(i) == 0 || !(tile_set->get_physics_layer_collision_layer(i) & mask)) {
						continue;
					}

					for (int j = 0; j < data->get_collision_polygons_count(i); ++j) {
						const auto& raw = data->get_collision_polygon_points(i, j);
						if (raw.size() < 2) {
							continue;
						}
						const auto polygon = flip_h || flip_v || transpose ? get_transformed_vertices(raw, flip_h, flip_v, transpose) : raw;
						float winding = 0.0f;
						for (int k = 0; k < polygon.size(); ++k) {
							winding += polygon[k].cross(polygon[(k + 1) % polygon.size()]);
						}

						// Forward: moving AABB corners against tile polygon edges.
						for (const Vector2& corner : cell_corners) {
							const Vector2 corner_to = corner + local_delta;
							for (int k = 0; k < polygon.size(); ++k) {
								const Variant hit = geom->segment_intersects_segment(corner, corner_to,
												polygon[k], polygon[(k + 1) % polygon.size()]);
								if (hit.get_type() == Variant::NIL) {
									continue;
								}

								const Vector2 local_pos = hit;
								const Vector2 pos = layer.to_global(local_pos + cell_origin);
								Vector2 normal = (polygon[(k + 1) % polygon.size()] - polygon[k]).orthogonal().normalized();
								if (winding < 0.0f) {
									normal = -normal;
								}
								normal = (layer.to_global(local_pos + normal + cell_origin) - pos).normalized();
								const float t = Math::clamp((local_pos - corner).dot(local_dir) / local_len, 0.0f, 1.0f);
								consider_hit(t, normal);
							}
						}

						// Backward: tile polygon vertices swept inversely against the starting AABB.
						for (int k = 0; k < polygon.size(); ++k) {
							const Vector2& vertex = polygon[k];
							if (const auto hit = FAABB::sweep_point_against_rect(vertex, -local_delta, cell_rect); hit.has_value()) {
								const Vector2 rev_hit = (*hit)[0];
								const Vector2 local_normal = -(*hit)[1];
								const Vector2 pos = layer.to_global(vertex + cell_origin);
								const Vector2 normal = (layer.to_global(vertex + local_normal + cell_origin) - pos).normalized();
								const float t = Math::clamp((rev_hit - vertex).dot(-local_dir) / local_len, 0.0f, 1.0f);
								consider_hit(t, normal);
							}
						}
					}
				}
			}
		}
	}

	if (found) {
		res.instantiate();
		res->set_hit_collider(const_cast<FTileCollider*>(this));
		res->set_hit_layer(const_cast<TileMapLayer*>(&layer));
		res->set_hit_point(aabb.get_center() + delta * best_t);
		res->set_hit_normal(best_normal);
	}
	return res;
}

bool FTileCollider::detect_aabb_in_layer(const TileMapLayer& layer, const Rect2& aabb, uint32_t mask) const {
	const Ref<TileSet> tile_set = layer.get_tile_set();
	if (tile_set.is_null()) {
		return false;
	}

	// TileMapLayer is assumed axis-aligned (no rotation or skew), so transforming
	// the two opposite corners suffices to obtain the local-space AABB.
	const Vector2 p0 = layer.to_local(aabb.position);
	const Vector2 p1 = layer.to_local(aabb.get_end());
	const Vector2 local_min = p0.min(p1);
	const Vector2 local_max = p0.max(p1);
	const Vector2 local_size = local_max - local_min;

	const Vector2i c0 = layer.local_to_map(local_min);
	const Vector2i c1 = layer.local_to_map(local_max);
	const int min_x = Math::min(c0.x, c1.x);
	const int max_x = Math::max(c0.x, c1.x);
	const int min_y = Math::min(c0.y, c1.y);
	const int max_y = Math::max(c0.y, c1.y);

	for (int x = min_x; x <= max_x; ++x) {
		for (int y = min_y; y <= max_y; ++y) {
			const auto coord = Vector2i{ x, y };
			if (const auto* data = layer.get_cell_tile_data(coord); data != nullptr && (get_tile_collision_layer(tile_set, data) & mask)) {
				const int alternative = layer.get_cell_alternative_tile(coord);
				const bool flip_h = (alternative & TileSetAtlasSource::TRANSFORM_FLIP_H) != 0;
				const bool flip_v = (alternative & TileSetAtlasSource::TRANSFORM_FLIP_V) != 0;
				const bool transpose = (alternative & TileSetAtlasSource::TRANSFORM_TRANSPOSE) != 0;
				const Rect2 cell_rect{ local_min - layer.map_to_local(coord), local_size };

				for (int i = 0; i < tile_set->get_physics_layers_count(); ++i) {
					if (data->get_collision_polygons_count(i) == 0 || !(tile_set->get_physics_layer_collision_layer(i) & mask)) {
						continue;
					}

					for (int j = 0; j < data->get_collision_polygons_count(i); ++j) {
						const auto& raw = data->get_collision_polygon_points(i, j);
						if (raw.size() < 3) {
							continue;
						}
						const auto polygon = flip_h || flip_v || transpose ? get_transformed_vertices(raw, flip_h, flip_v, transpose) : raw;
						if (intersect_polygon(cell_rect, polygon)) {
							return true;
						}
					}
				}
			}
		}
	}

	return false;
}

TypedArray<FHitResult> FTileCollider::hit_segment(const Vector2& from, const Vector2& to, uint32_t mask) const {
	TypedArray<FHitResult> results;
	if (!(mask & get_collision_layer()) || !(get_collision_mode() & COLLISION_ONLY)) {
		return results;
	}

	Vector<const TileMapLayer*> visited;
	for (const auto& path : collision_layers) {
		if (const auto* layer = get_node<TileMapLayer>(NodePath{ path }); layer != nullptr && !visited.has(layer)) {
			visited.push_back(layer);
			if (Ref<FHitResult> res = hit_segment_in_layer(*layer, from, to, mask); !res.is_null()) {
				results.push_back(res);
			}
		}
	}
	return results;
}

TypedArray<FHitResult> FTileCollider::sweep_aabb(const Rect2& aabb, const Vector2& delta, uint32_t mask) const {
	TypedArray<FHitResult> results;
	if (!(mask & get_collision_layer()) || !(get_collision_mode() & COLLISION_ONLY)) {
		return results;
	}

	Vector<const TileMapLayer*> visited;
	for (const auto& path : collision_layers) {
		if (const auto* layer = get_node<TileMapLayer>(NodePath{ path }); layer != nullptr && !visited.has(layer)) {
			visited.push_back(layer);
			if (Ref<FHitResult> res = sweep_aabb_in_layer(*layer, aabb, delta, mask); !res.is_null()) {
				results.push_back(res);
			}
		}
	}
	return results;
}

Vector<OverlapResult> FTileCollider::detect_aabb(const Rect2& aabb, uint32_t mask) const {
	Vector<OverlapResult> results;
	if (!(mask & get_collision_layer()) || !(get_collision_mode() & QUERY_ONLY)) {
		return results;
	}

	Vector<TileMapLayer*> visited;
	for (const auto& path : query_layers) {
		if (auto* layer = get_node<TileMapLayer>(NodePath{ path }); layer != nullptr && !visited.has(layer)) {
			visited.push_back(layer);
			if (detect_aabb_in_layer(*layer, aabb, mask)) {
				results.push_back(OverlapResult{ const_cast<FTileCollider*>(this), layer });
			}
		}
	}
	return results;
}

void FTileCollider::emit_actor_entered_signal(FActor* actor, bool is_entered, TileMapLayer* layer) {
	emit_signal(is_entered ? StringName{ "on_actor_entered" } : StringName{ "on_actor_exited" }, actor, layer);
}

void FTileCollider::emit_actor_collision_signal(FActor* actor, bool is_begun, TileMapLayer* layer) {
	emit_signal(is_begun ? StringName{ "actor_collision_begun" } : StringName{ "actor_collision_ended" }, actor, layer);
}

}	 // namespace fragile::framework::physics
