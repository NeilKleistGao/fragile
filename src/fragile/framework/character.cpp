
#include "fragile/framework/character.h"

#include "../../../include/fragile/framework/physics/aabb.h"
#include "fragile/framework/animator.h"
#include "fragile/framework/input_component.h"
#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"
#include "fragile/utils/type_check.h"

namespace fragile::framework {

void FCharacter::_bind_methods() {
	ADD_METHOD(FCharacter, get_input_component);
}
void FCharacter::_notification(int p_what) {
	FPawn::_notification(p_what);

	if (p_what == NOTIFICATION_READY) {
		utils::init_with<physics::FAABB>(this, "Box");
		auto* sprite = utils::init_with<AnimatedSprite2D>(this, "Sprite");
		auto* animator = utils::init_with<FAnimator>(this, "Animator");

		if (sprite == nullptr) {
			sprite = utils::get_first_child_of<AnimatedSprite2D>(this);
		}
		if (animator == nullptr) {
			animator = utils::get_first_child_of<FAnimator>(this);
		}

		animator->set_linked_sprite(sprite);
	}
}

FInputComponent* FCharacter::get_input_component() const {
	return utils::get_first_child_of<FInputComponent>(this);
}

}	 // namespace fragile::framework
