#include "fragile/framework/tile_map.h"

#include "fragile/framework/tile/terrain_profile.h"
#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"

#include <godot_cpp/classes/geometry2d.hpp>
#include <godot_cpp/classes/tile_data.hpp>
#include <godot_cpp/classes/tile_map_layer.hpp>
#include <godot_cpp/classes/tile_set_atlas_source.hpp>

namespace fragile::framework {

void FTileMap::_bind_methods() {
	ADD_BOOL_PROPERTY(FTileMap, enable_y_sorting_recursively);
	ADD_NODE_PATH_PROPERTIES(FTileMap, collision_layers, "layer");
}

uint32_t FTileMap::get_tile_collision_layer(const Ref<TileSet>& set, const TileData* data) {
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

PackedVector2Array FTileMap::get_transformed_vertices(const PackedVector2Array& p_vertices, bool p_flip_h, bool p_flip_v, bool p_transpose, bool p_preserve_winding_order) {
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

void FTileMap::validate_children() const {
	for (const auto& node : get_children()) {
		if (cast_to<TileMapLayer>(node) == nullptr) {
			print_error("FTileMap should only maintain TileMapLayer layers.");
		}
	}
}

void FTileMap::_notification(int p_what) {
	FActor::_notification(p_what);

	switch (p_what) {
		case NOTIFICATION_CHILD_ORDER_CHANGED:
			validate_children();
			if (utils::is_in_editor()) {
				update_configuration_warnings();
			}
			break;
		case NOTIFICATION_READY:
			validate_children();
			break;
		default:;
	}
}

PackedStringArray FTileMap::_get_configuration_warnings() const {
	PackedStringArray warnings;
	for (const auto& node : get_children()) {
		if (cast_to<TileMapLayer>(node) == nullptr) {
			warnings.push_back("FTileMap should only maintain TileMapLayer layers.");
		}
	}

	return warnings;
}
void FTileMap::set_enable_y_sorting_recursively(bool flag) {
	enable_y_sorting_recursively = flag;
	set_y_sort_enabled(flag);
	for (const auto& node : get_children()) {
		if (auto* layer = cast_to<TileMapLayer>(node); layer != nullptr) {
			layer->set_y_sort_enabled(flag);
		}
	}
}

Ref<physics::FHitResult> FTileMap::hit_point(const Vector2& point, uint32_t mask) {
	Ref<physics::FHitResult> res;
	if (!(mask & get_collision_layer())) {
		return res;
	}
	// TODO: check terrain to see whether we need collision or area enter detection
	// const auto profile = tile::FTerrainProfile::get_singleton();
	// if (profile == nullptr) {
	// 	return res;
	// }

	for (const auto& path : collision_layers) {
		if (const auto* layer = get_node<TileMapLayer>(NodePath{ path }); layer != nullptr) {
			const auto coord = layer->local_to_map(layer->to_local(point));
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

					for (int j = 0; j < data->get_collision_polygons_count(i); ++j) {
						const auto& raw = data->get_collision_polygon_points(i, j);
						const auto polygon = flip_h || flip_v || transpose ? get_transformed_vertices(raw, flip_h, flip_v, transpose) : raw;
						if (const auto local = layer->to_local(point) - layer->map_to_local(coord); Geometry2D::get_singleton()->is_point_in_polygon(local, polygon)) {
							res.instantiate();
							res->set_hit_actor(this);
							res->set_hit_point(point);
							return res;
						}
					}
				}
			}
		}
	}

	return res;
}

Ref<physics::FHitResult> FTileMap::hit_segment(const Vector2& from, const Vector2& to, uint32_t mask) {
	Ref<physics::FHitResult> res;
	if (!(mask & get_collision_layer())) {
		return res;
	}
	// TODO: check terrain to see whether we need collision or area enter detection
	// const auto profile = tile::FTerrainProfile::get_singleton();
	// if (profile == nullptr) {
	// 	return res;
	// }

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
								for (int k = 0; k < polygon.size(); ++k) {
									const Variant hit = Geometry2D::get_singleton()->segment_intersects_segment(local_from, local_to,
													polygon[k], polygon[(k + 1) % polygon.size()]);
									if (hit.get_type() != Variant::NIL) {
										Vector2 pos = hit;
										pos = layer->to_global(pos + layer->map_to_local(coord));
										res.instantiate();
										res->set_hit_actor(this);
										res->set_hit_point(pos);
										return res;
									}
								}
							}
						}
					}
				}
			}
		}
	}

	return res;
}

bool FTileMap::can_be_collided() {
	return !collision_layers.is_empty();
}

}	 // namespace fragile::framework
