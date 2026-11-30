#include "fragile/framework/animator.h"

#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"
#include "fragile/utils/type_check.h"
#include "godot_cpp/classes/animation_player.hpp"

namespace fragile::framework {

void FAnimator::_bind_methods() {
	ADD_METHOD(FAnimator, set_blend_space2d_parameter, "name", "vec");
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

}	 // namespace fragile::framework
