#include "fragile/framework/animator.h"

#include "fragile/utils/editor.h"
#include "godot_cpp/classes/animation_player.hpp"

namespace fragile::framework {

void FAnimator::_bind_methods() {
}

void FAnimator::_ready() {
	FInfo::_ready();

	utils::init_with<AnimationTree>(this, "AnimationTree");
}

}	 // namespace fragile::framework
