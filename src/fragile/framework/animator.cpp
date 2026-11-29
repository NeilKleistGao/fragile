#include "fragile/framework/animator.h"

#include "fragile/utils/editor.h"
#include "fragile/utils/type_check.h"
#include "godot_cpp/classes/animation_player.hpp"

namespace fragile::framework {

void FAnimator::_bind_methods() {
}

void FAnimator::_notification(int p_what) {
	FInfo::_notification(p_what);

	if (p_what != NOTIFICATION_PREDELETE) {
		return;
	}

	animation_tree = nullptr;
}

void FAnimator::_ready() {
	FInfo::_ready();

	animation_tree = utils::init_with<AnimationTree>(this, "AnimationTree");
}

}	 // namespace fragile::framework
