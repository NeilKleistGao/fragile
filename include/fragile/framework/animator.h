#ifndef __FRAGILE_ANIMATOR_H__
#define __FRAGILE_ANIMATOR_H__

#include "animation/flipbook_data.h"
#include "animation/flipbook_state.h"
#include "info.h"

#include <godot_cpp/classes/animation_tree.hpp>

namespace fragile::framework {

/**
 * @brief Links an AnimatedSprite2D to the animation tree that drives it.
 *
 * FCharacter creates one next to its sprite and connects the two with
 * set_linked_sprite(); an AnimationTree child (created by FAnimator at
 * ready) then holds the flipbook state machine whose states animate that
 * sprite. The flipbook nodes resolve their sprite by finding this animator
 * as the animation tree's parent, so the animator is the bridge between the
 * tree and the sprite it animates.
 *
 * The linked sprite is never owned or freed here.
 */
class FAnimator : public FInfo {
	GDCLASS(FAnimator, FInfo)

private:
	/**
	 * @brief Sprite whose flipbook the linked animation tree drives.
	 *
	 * Assigned through set_linked_sprite(); may be @c nullptr before that.
	 * Never owned here.
	 */
	AnimatedSprite2D* linked_sprite{ nullptr };

	AnimationTree* animation_tree{ nullptr };

	Callable on_animation_finished_callable{};

	Ref<animation::FFlipbookData> flipbook_data;

	StringName last_animation{ "" };

	uint32_t last_frame{ 0 };

	void update_animation_info(const StringName& name, uint32_t frame);

	void on_sprite_animation_changed();
	void on_sprite_frame_changed();
	void on_sprite_animation_finished();

protected:
	static void _bind_methods();

public:
	FAnimator();

	void _notification(int p_what);

	/**
	 * @brief Sets the sprite the flipbook states animate.
	 *
	 * @param sprite Sprite to drive; only stored, never owned or freed here.
	 */
	void set_linked_sprite(AnimatedSprite2D* sprite);

	/**
	 * @brief Returns the sprite the flipbook states animate.
	 *
	 * @return The linked sprite, or @c nullptr when none is linked.
	 */
	[[nodiscard]] AnimatedSprite2D* get_linked_sprite() const { return linked_sprite; }

	/**
	 * @brief Drives a blend-space parameter of the linked animation tree.
	 *
	 * Writes @p vec to the @c blend_position of the blend-space node named
	 * @p name inside the animator's first AnimationTree child
	 * ("parameters/@p name/blend_position"), which is how AnimationTree
	 * blend spaces are steered from code. A no-op when the animator has no
	 * animation tree child.
	 *
	 * @param name Name of the blend-space node inside the animation tree.
	 * @param vec Blend position to apply.
	 */
	void set_blend_space2d_parameter(const StringName& name, const Vector2& vec) const;

	void play_animation(const StringName& name, float speed, bool is_backward) const;

	void on_animation_finished();

	void set_flipbook_data(const Ref<animation::FFlipbookData>& data) { flipbook_data = data; }
	[[nodiscard]] Ref<animation::FFlipbookData> get_flipbook_data() const { return flipbook_data; }
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_ANIMATOR_H__
