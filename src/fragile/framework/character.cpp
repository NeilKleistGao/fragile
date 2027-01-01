
#include "fragile/framework/character.h"

#include "fragile/framework/animator.h"
#include "fragile/framework/input_component.h"
#include "fragile/framework/physics/aabb.h"
#include "fragile/top_down/top_down_movement_component.h"
#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"
#include "fragile/utils/type_check.h"

#include <godot_cpp/classes/camera2d.hpp>

namespace fragile::framework {

void FCharacter::_bind_methods() {
	ADD_METHOD(FCharacter, get_input_component);
	ADD_METHOD(FCharacter, launch, "v", "override");
	ADD_METHOD(FCharacter, get_camera);
}
void FCharacter::_notification(int p_what) {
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

void FCharacter::launch(const Vector2& v, bool override) const {
	// TODO: Add a general movement component
	auto* movement_component = utils::get_first_child_of<top_down::FTopDownMovementComponent>(this);
	if (movement_component == nullptr) {
		print_error("no movement component found.");
		return;
	}

	movement_component->launch(v, override);
}

Camera2D* FCharacter::get_camera() const {
	return utils::get_first_child_of<Camera2D>(this);
}

}	 // namespace fragile::framework
