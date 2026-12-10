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

	/**
	 * @brief Animation tree that drives the linked sprite's flipbook states.
	 *
	 * Created as a child at ready when the animator has none (see
	 * fragile::utils::init_with), otherwise an existing AnimationTree child
	 * is taken over.
	 */
	AnimationTree* animation_tree{ nullptr };

	/** @brief Callable bound to on_animation_finished(), reused to (dis)connect the sprite's @c animation_finished signal. */
	Callable on_animation_finished_callable{};

	/** @brief Flipbook metadata looked up per frame to emit @c on_frame_event; see set_flipbook_data(). */
	Ref<animation::FFlipbookData> flipbook_data;

	/** @brief Animation name reported by the latest update_animation_info(); part of the duplicate-event guard. */
	StringName last_animation{ "" };

	/** @brief Frame index reported by the latest update_animation_info(); part of the duplicate-event guard. */
	uint32_t last_frame{ 0 };

	/**
	 * @brief Reports one sprite frame to the flipbook data and emits @c on_frame_event.
	 *
	 * Looks the frame's event and data up in flipbook_data and emits
	 * @c on_frame_event with both when either is set; a frame without an
	 * entry emits nothing. The (@p name, @p frame) pair of the latest report
	 * is remembered, so reporting it again is a no-op.
	 *
	 * @param name Animation the sprite is playing.
	 * @param frame Frame index to report.
	 */
	void update_animation_info(const StringName& name, uint32_t frame);

	/** @brief Handles the sprite's @c animation_changed signal by reporting frame 0 of the new animation. */
	void on_sprite_animation_changed();

	/**
	 * @brief Handles the sprite's @c frame_changed signal by reporting the new frame.
	 *
	 * A looping animation always reports; a non-looping one only reports while
	 * its frames advance, which keeps the stale frame-0 re-emission at the end
	 * of the animation from producing an event.
	 */
	void on_sprite_frame_changed();

	/** @brief Handles the sprite's @c animation_finished / @c animation_looped signals by reporting the frame index one past the animation's last frame. */
	void on_sprite_animation_finished();

protected:
	static void _bind_methods();

public:
	/** @brief Creates the @c animation_finished callable reused to end a play_animation() one-shot. */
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

	/**
	 * @brief Plays one flipbook animation directly on the linked sprite.
	 *
	 * A one-shot outside the animation tree: the tree is deactivated while
	 * the animation plays and reactivated by on_animation_finished() when the
	 * sprite is done, which then also emits @c on_animation_play_finished.
	 * Prints an error and does nothing when no sprite is linked.
	 *
	 * @param name Animation to play on the sprite.
	 * @param speed Playback speed factor.
	 * @param is_backward Whether to play the animation in reverse.
	 */
	void play_animation(const StringName& name, float speed, bool is_backward) const;

	/**
	 * @brief Ends the play_animation() one-shot and emits @c on_animation_play_finished.
	 *
	 * Reactivates the animation tree and disconnects itself from the
	 * sprite's @c animation_finished signal again.
	 */
	void on_animation_finished();

	/** @brief Sets the flipbook metadata used to emit @c on_frame_event. */
	void set_flipbook_data(const Ref<animation::FFlipbookData>& data) { flipbook_data = data; }
	/** @brief Returns the flipbook metadata used to emit @c on_frame_event. */
	[[nodiscard]] Ref<animation::FFlipbookData> get_flipbook_data() const { return flipbook_data; }
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_ANIMATOR_H__
