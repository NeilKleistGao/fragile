#include "fragile/framework/physics/tile_collider.h"

#include "fragile/utils/register_helper.h"

#include <godot_cpp/classes/geometry2d.hpp>
#include <godot_cpp/classes/tile_data.hpp>
#include <godot_cpp/classes/tile_map_layer.hpp>
#include <godot_cpp/classes/tile_set_atlas_source.hpp>

namespace fragile::framework::physics {

uint32_t FTileCollider::get_tile_collision_layer(const Ref<TileSet>& set, const TileData* data) {
	if (data == nullptr) {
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

void FTileCollider::_bind_methods() {
	ADD_NODE_PATH_PROPERTIES(FTileCollider, collision_layers, "layers");
}

StringName FTileCollider::get_shape_class_name() const {
	return "<NOTHING>";
}

Ref<FHitResult> FTileCollider::hit_segment(const Vector2& from, const Vector2& to, uint32_t mask) const {
	Ref<FHitResult> res;
	if (!(mask & get_collision_layer())) {
		return res;
	}

	bool found = false;
	float closest = 0.0f;
	Vector2 closest_point;
	Vector2 closest_normal;
	for (const auto& path : collision_layers) {
		if (const auto* layer = get_node<TileMapLayer>(NodePath{ path }); layer != nullptr) {
			const auto from_coord = layer->local_to_map(layer->to_local(from));
			const auto to_coord = layer->local_to_map(layer->to_local(to));
			for (int x = Math::min(from_coord.x, to_coord.x); x <= Math::max(from_coord.x, to_coord.x); ++x) {
				for (int y = Math::min(from_coord.y, to_coord.y); y <= Math::max(from_coord.y, to_coord.y); ++y) {
					const auto coord = Vector2i{ x, y };
					if (const auto* data = layer->get_cell_tile_data(coord); data != nullptr) {
						const auto& tile_set = layer->get_tile_set();
						// Per-cell transform flags, mirroring the engine's tile physics.
						const int alternative = layer->get_cell_alternative_tile(coord);
						const bool flip_h = (alternative & TileSetAtlasSource::TRANSFORM_FLIP_H) != 0;
						const bool flip_v = (alternative & TileSetAtlasSource::TRANSFORM_FLIP_V) != 0;
						const bool transpose = (alternative & TileSetAtlasSource::TRANSFORM_TRANSPOSE) != 0;
						for (int i = 0; i < tile_set->get_physics_layers_count(); ++i) {
							if (data->get_collision_polygons_count(i) == 0 || !(tile_set->get_physics_layer_collision_layer(i) & mask)) {
								continue;
							}

							const auto local_from = layer->to_local(from) - layer->map_to_local(coord);
							const auto local_to = layer->to_local(to) - layer->map_to_local(coord);
							for (int j = 0; j < data->get_collision_polygons_count(i); ++j) {
								const auto& raw = data->get_collision_polygon_points(i, j);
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
									const auto pos = layer->to_global(local_pos + layer->map_to_local(coord));
									auto normal = (polygon[(k + 1) % polygon.size()] - polygon[k]).orthogonal().normalized();
									if (winding < 0.0f) {
										normal = -normal;
									}
									normal = (layer->to_global(local_pos + normal + layer->map_to_local(coord)) - pos).normalized();
									if (const float distance = (pos - from).length_squared(); !found || distance < closest || (Math::is_equal_approx(distance, closest) && normal.dot(to - from) < closest_normal.dot(to - from))) {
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
		}
	}

	if (found) {
		res.instantiate();
		res->set_hit_collider(const_cast<FTileCollider*>(this));
		res->set_hit_point(closest_point);
		res->set_hit_normal(closest_normal);
	}
	return res;
}

}	 // namespace fragile::framework::physics
