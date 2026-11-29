
#include "fragile/framework/character.h"

#include "fragile/framework/animator.h"
#include "fragile/framework/input_component.h"
#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"
#include "fragile/utils/type_check.h"

namespace fragile::framework {

void FCharacter::_bind_methods() {
	ADD_METHOD(FCharacter, get_input_component);
}

void FCharacter::_ready() {
	FPawn::_ready();

	utils::init_with<AnimatedSprite2D>(this, "Sprite");
	utils::init_with<FAnimator>(this, "Animator");
}

FInputComponent* FCharacter::get_input_component() const {
	return utils::get_first_child_of<FInputComponent>(this);
}

}	 // namespace fragile::framework
