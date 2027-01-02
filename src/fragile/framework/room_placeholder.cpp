#include "fragile/framework/room_placeholder.h"

#include "fragile/framework/asset_loader.h"
#include "fragile/framework/room.h"
#include "fragile/utils/editor.h"
#include "fragile/utils/type_check.h"

#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/packed_scene.hpp>
#include <godot_cpp/classes/rectangle_shape2d.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/resource_uid.hpp>
#include <godot_cpp/classes/theme_db.hpp>
#include <godot_cpp/core/memory.hpp>

namespace fragile::framework {

void FRoomPlaceholder::_bind_methods() {
	ADD_COLOR_PROPERTY(FRoomPlaceholder, debug_color, "color");
	ADD_FILE_PROPERTY(FRoomPlaceholder, room_path, "path", "*.tscn,*.scn");
	ADD_NODE_PATH_PROPERTIES(FRoomPlaceholder, neighbors, "arr");
	ADD_STORAGE_PROPERTY(FRoomPlaceholder, room_size, "size", VECTOR2);
}

void FRoomPlaceholder::set_room_path(const String& path) {
	room_path = path;
	if (utils::is_in_editor() && is_inside_tree()) {
		sync_room_data();
		queue_redraw();
	}
}

void FRoomPlaceholder::set_room_size(const Vector2& size) {
	room_size = size;
	if (size.x <= 0.0f || size.y <= 0.0f) {
		set_shape(nullptr);
		return;
	}

	Ref<RectangleShape2D> rect_shape = cast_to<RectangleShape2D>(shape.ptr());
	if (rect_shape.is_null()) {
		rect_shape.instantiate();
		set_shape(rect_shape);
	}
	rect_shape->set_size(size);
}

void FRoomPlaceholder::sync_room_data() {
	data_broken = false;
	if (room_path.is_empty()) {
		set_room_size(Vector2{});
		return;
	}

	auto* loader = ResourceLoader::get_singleton();
	if (loader == nullptr || !loader->exists(room_path)) {
		data_broken = true;
		set_room_size(Vector2{});
		return;
	}

	const Ref<PackedScene> scene = loader->load(room_path, "PackedScene");
	if (scene.is_null() || !utils::is_scene_root_derived_from(scene, StringName{ "FRoom" })) {
		data_broken = true;
		set_room_size(Vector2{});
		return;
	}

	Node* root_node = scene->instantiate();
	if (root_node == nullptr) {
		data_broken = true;
		set_room_size(Vector2{});
		return;
	}

	const auto* room = cast_to<FRoom>(root_node);
	Vector2 resolved_size{};
	if (room != nullptr) {
		if (const Ref<Shape2D> room_shape = room->get_shape(); room_shape.is_valid()) {
			if (const auto* rect_shape = cast_to<RectangleShape2D>(room_shape.ptr()); rect_shape != nullptr) {
				resolved_size = rect_shape->get_size();
			}
		}
	}
	memdelete(root_node);

	if (resolved_size.x <= 0.0f || resolved_size.y <= 0.0f) {
		data_broken = true;
		set_room_size(Vector2{});
		return;
	}

	set_room_size(resolved_size);
}

void FRoomPlaceholder::draw_centered_text(const String& text, const Vector2& center, const Color& color) const {
	auto* theme_db = ThemeDB::get_singleton();
	if (theme_db == nullptr) {
		return;
	}

	const Ref<Font> font = theme_db->get_fallback_font();
	if (font.is_null()) {
		return;
	}

	constexpr int32_t font_size{ 12 };
	const Vector2 text_size = font->get_string_size(text, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size);
	const float baseline_offset = (font->get_ascent(font_size) - font->get_descent(font_size)) * 0.5f;
	const Vector2 text_pos{ center.x - text_size.x * 0.5f, center.y + baseline_offset };

	constexpr Color outline_color{ 0.0f, 0.0f, 0.0f, 0.85f };
	draw_string_outline(font, text_pos, text, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size, 2, outline_color);
	draw_string(font, text_pos, text, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size, color);
}

void FRoomPlaceholder::_notification(int p_what) {
	if (p_what == NOTIFICATION_READY && utils::is_in_editor()) {
		sync_room_data();
		queue_redraw();
	}
	else if (p_what == NOTIFICATION_PREDELETE) {
		room = nullptr;
	}
}

void FRoomPlaceholder::_draw() {
	if (!utils::is_in_editor() || room_path.is_empty()) {
		return;
	}

	if (data_broken || !shape.is_valid()) {
		constexpr Color broken_color{ 1.0f, 0.25f, 0.25f, 1.0f };
		draw_centered_text("DATA BROKEN", Vector2{}, broken_color);
		return;
	}

	draw_container();
	constexpr Color label_color{ 1.0f, 1.0f, 1.0f, 1.0f };
	draw_centered_text(ResourceUID::ensure_path(room_path), get_room_rect().get_center(), label_color);
}

FRoom* FRoomPlaceholder::get_room() const {
	for (const auto& child : get_children()) {
		if (auto* room = cast_to<FRoom>(child); room != nullptr) {
			return room;
		}
	}

	return nullptr;
}

void FRoomPlaceholder::request_loading(const Callable& callback, bool is_critical) {
	auto* loader = FAssetLoader::get_singleton();
	loader->load(this, room_path, "PackedScene", callback, is_critical);
}

void FRoomPlaceholder::activate() {
	if (!room_scene.is_null() && room_scene.is_valid()) {
		auto* obj = room_scene->instantiate();
		room = cast_to<FRoom>(obj);
		if (room != nullptr) {
			add_child(room);
			return;
		}

		memdelete(obj);
	}

	print_error(String{ "cannot create room " } + room_path);
}

void FRoomPlaceholder::shutdown() {
	if (!is_active()) {
		return;
	}

	remove_child(room);
	room->queue_free();
	room = nullptr;
}

void FRoomPlaceholder::discard() {
	// TODO: release data
}

void FRoomPlaceholder::get_neighbors_within(TypedArray<FRoomPlaceholder>& res, uint8_t step) const {
	if (step == 1) {
		for (const auto& v : neighbors) {
			const auto* next = get_node<FRoomPlaceholder>(v);
			res.push_back(next);
		}
	}
	else {
		for (const auto& v : neighbors) {
			const auto* next = get_node<FRoomPlaceholder>(v);
			res.push_back(next);
			next->get_neighbors_exact(res, step - 1);
		}
	}
}

void FRoomPlaceholder::get_neighbors_exact(TypedArray<FRoomPlaceholder>& res, uint8_t step) const {
	if (step == 1) {
		for (const auto& v : neighbors) {
			const auto* next = get_node<FRoomPlaceholder>(v);
			res.push_back(next);
		}
	}
	else {
		for (const auto& v : neighbors) {
			const auto* next = get_node<FRoomPlaceholder>(v);
			next->get_neighbors_exact(res, step - 1);
		}
	}
}

FRoomPlaceholder* FRoomPlaceholder::get_neighbor(uint32_t index) {
	const auto& ele = neighbors[index];
	const NodePath path = ele;
	return get_node<FRoomPlaceholder>(path);
}

}	 // namespace fragile::framework
