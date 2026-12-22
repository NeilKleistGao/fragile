#include "fragile/framework/animator.h"

#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"
#include "fragile/utils/type_check.h"

#include <godot_cpp/classes/animation_player.hpp>

namespace fragile::framework {

void FAnimator::_bind_methods() {
	ADD_METHOD(FAnimator, set_blend_space2d_parameter, "name", "vec");
	ADD_METHOD(FAnimator, play_animation, "name", "speed", "is_backward");

	ADD_SIGNAL(MethodInfo{ "on_animation_play_finished" });
	ADD_SIGNAL(MethodInfo("on_frame_event", PropertyInfo(Variant::STRING_NAME, "event_name"), PropertyInfo(Variant::NIL, "data")));

	ADD_OBJECT_PROPERTY(FAnimator, flipbook_data, "data", "FFlipbookData");
}

FAnimator::FAnimator() {
	on_animation_finished_callable = callable_mp(this, &FAnimator::on_animation_finished);
}

void FAnimator::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_READY: {
			animation_tree = utils::init_with<AnimationTree>(this, "AnimationTree");

			FRAGILE_RUNTIME_API;

			if (animation_tree == nullptr) {
				animation_tree = utils::get_first_child_of<AnimationTree>(this);
				if (animation_tree == nullptr) {
					print_error("no animation tree for animator.");
					return;
				}
			}

			animation_tree->set_advance_expression_base_node(animation_tree->get_path_to(this));
		} break;
		case NOTIFICATION_PREDELETE: {
			animation_tree = nullptr;
			linked_sprite = nullptr;
		} break;
	}
}

void FAnimator::set_linked_sprite(AnimatedSprite2D* sprite) {
	if (linked_sprite != nullptr && !utils::is_in_editor()) {
		linked_sprite->disconnect("animation_changed", callable_mp(this, &FAnimator::on_sprite_animation_changed));
		linked_sprite->disconnect("animation_finished", callable_mp(this, &FAnimator::on_sprite_animation_finished));
		linked_sprite->disconnect("animation_looped", callable_mp(this, &FAnimator::on_sprite_animation_finished));
		linked_sprite->disconnect("frame_changed", callable_mp(this, &FAnimator::on_sprite_frame_changed));
	}

	linked_sprite = sprite;

	if (linked_sprite != nullptr && !utils::is_in_editor()) {
		linked_sprite->connect("animation_changed", callable_mp(this, &FAnimator::on_sprite_animation_changed));
		linked_sprite->connect("animation_finished", callable_mp(this, &FAnimator::on_sprite_animation_finished));
		linked_sprite->connect("animation_looped", callable_mp(this, &FAnimator::on_sprite_animation_finished));
		linked_sprite->connect("frame_changed", callable_mp(this, &FAnimator::on_sprite_frame_changed));
	}
}

void FAnimator::set_blend_space2d_parameter(const StringName& name, const Vector2& vec) const {
	if (animation_tree == nullptr) {
		return;
	}

	animation_tree->set(StringName{ "parameters/" } + name + StringName{ "/blend_position" }, vec);
}

void FAnimator::play_animation(const StringName& name, float speed, bool is_backward) const {
	if (animation_tree != nullptr) {
		animation_tree->set_active(false);
	}

	if (linked_sprite == nullptr) {
		print_error("no AnimatedSprite found.");
		return;
	}

	if (!linked_sprite->is_connected("animation_finished", on_animation_finished_callable)) {
		linked_sprite->connect("animation_finished", on_animation_finished_callable);
	}
	linked_sprite->play(name, speed, is_backward);
}

void FAnimator::on_animation_finished() {
	if (animation_tree != nullptr) {
		animation_tree->set_active(true);
	}

	if (linked_sprite != nullptr && linked_sprite->is_connected("animation_finished", on_animation_finished_callable)) {
		linked_sprite->disconnect("animation_finished", on_animation_finished_callable);
	}
	emit_signal(StringName{ "on_animation_play_finished" });
}

void FAnimator::update_animation_info(const StringName& name, uint32_t frame) {
	if (flipbook_data.is_null() || !flipbook_data.is_valid() || (name == last_animation && frame == last_frame)) {
		return;
	}

	last_animation = name;
	last_frame = frame;

	const auto& data = flipbook_data->get_data(name, frame);
	const auto& event = flipbook_data->get_event(name, frame);

	if (data.get_type() != Variant::NIL || !event.is_empty()) {
		emit_signal(StringName{ "on_frame_event" }, event, data);
	}
}

void FAnimator::on_sprite_animation_changed() {
	update_animation_info(linked_sprite->get_animation(), 0);
}

void FAnimator::on_sprite_frame_changed() {
	const auto& name = linked_sprite->get_animation();
	const auto& frame = linked_sprite->get_frame();
	// prevent godot from sending a signal with old, finished animation and frame 0 again
	if (const auto& frames = linked_sprite->get_sprite_frames(); frames->get_animation_loop(name) || frame > last_frame) {
		update_animation_info(name, frame);
	}
}

void FAnimator::on_sprite_animation_finished() {
	update_animation_info(linked_sprite->get_animation(), linked_sprite->get_sprite_frames()->get_frame_count(linked_sprite->get_animation()));
}

}	 // namespace fragile::framework
