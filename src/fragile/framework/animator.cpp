#include "fragile/framework/animator.h"

#include "fragile/utils/editor.h"
#include "fragile/utils/type_check.h"
#include "godot_cpp/classes/animation_player.hpp"
#include "godot_cpp/classes/animation_tree.hpp"

namespace fragile::framework {

void FAnimator::_bind_methods() {
}

void FAnimator::_ready() {
	FInfo::_ready();

	const auto* player = utils::init_with<AnimationPlayer>(this, "AnimationPlayer");
	auto* tree = utils::init_with<AnimationTree>(this, "AnimationTree");

	if (utils::is_in_editor()) {
		if (player == nullptr) {
			player = utils::get_first_child_of<AnimationPlayer>(this);	// load existing one
		}

		if (tree != nullptr) {	// new tree
			tree->set_animation_player(player->get_path());
		}
	}
}

}	 // namespace fragile::framework
