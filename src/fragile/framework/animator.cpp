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

	utils::init_with<AnimationTree>(this, "AnimationTree");
}

}	 // namespace fragile::framework
