#include "fragile/framework/animator.h"

#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"
#include "fragile/utils/type_check.h"
#include "godot_cpp/classes/animation_player.hpp"

namespace fragile::framework {

void FAnimator::_bind_methods() {
	ADD_METHOD(FAnimator, set_blend_space2d_parameter, "name", "vec");
	ADD_METHOD(FAnimator, play_animation, "name", "speed", "is_backward");

	ADD_SIGNAL(MethodInfo{ "on_animation_play_finished" });
}

FAnimator::FAnimator() {
	on_animation_finished_callable = callable_mp(this, &FAnimator::on_animation_finished);
}

void FAnimator::_notification(int p_what) {
	if (p_what != NOTIFICATION_READY) {
		return;
	}

	auto* animation_tree = utils::init_with<AnimationTree>(this, "AnimationTree");

	FRAGILE_RUNTIME_API;

	if (animation_tree == nullptr) {
		animation_tree = utils::get_first_child_of<AnimationTree>(this);
		if (animation_tree == nullptr) {
			print_error("no animation tree for animator.");
			return;
		}
	}

	animation_tree->set_advance_expression_base_node(animation_tree->get_path_to(this));
}

void FAnimator::set_blend_space2d_parameter(const StringName& name, const Vector2& vec) const {
	auto* animation_tree = utils::get_first_child_of<AnimationTree>(this);
	if (animation_tree == nullptr) {
		return;
	}

	animation_tree->set(StringName{ "parameters/" } + name + StringName{ "/blend_position" }, vec);
}

void FAnimator::play_animation(const StringName& name, float speed, bool is_backward) const {
	if (auto* animation_tree = utils::get_first_child_of<AnimationTree>(this); animation_tree != nullptr) {
		animation_tree->set_active(false);
	}

	if (linked_sprite == nullptr) {
		print_error("no AnimatedSprite found.");
		return;
	}

	if (!linked_sprite->has_connections("animation_finished")) {
		linked_sprite->connect("animation_finished", on_animation_finished_callable);
	}
	linked_sprite->play(name, speed, is_backward);
}

void FAnimator::on_animation_finished() {
	if (auto* animation_tree = utils::get_first_child_of<AnimationTree>(this); animation_tree != nullptr) {
		animation_tree->set_active(true);
	}

	linked_sprite->disconnect("animation_finished", on_animation_finished_callable);
	emit_signal("on_animation_play_finished");
}

}	 // namespace fragile::framework
