#include "fragile/framework/animator.h"

#include "fragile/utils/editor.h"
#include "fragile/utils/type_check.h"
#include "godot_cpp/classes/animation_player.hpp"

namespace fragile::framework {

void FAnimator::_bind_methods() {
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

}	 // namespace fragile::framework
