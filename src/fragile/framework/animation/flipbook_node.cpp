#include "fragile/framework/animation/flipbook_node.h"

#include "fragile/framework/animator.h"

#include <godot_cpp/classes/sprite_frames.hpp>

namespace fragile::framework::animation {

namespace {

/**
 * @brief Builds the six-float array the engine turns into a NodeTimeInfo.
 *
 * The engine's _array_to_node_time_info() rejects anything that is not
 * exactly six floats, so every return path of _process_animation_node()
 * has to go through this helper.
 */
PackedFloat32Array make_node_info(double duration, double position, double output_delta, bool loop, bool will_end) {
	PackedFloat32Array node_info;
	node_info.resize(6);

	node_info[0] = static_cast<float>(duration);
	node_info[1] = static_cast<float>(position);
	node_info[2] = static_cast<float>(output_delta);
	node_info[3] = static_cast<float>(loop ? Animation::LOOP_LINEAR : Animation::LOOP_NONE);
	node_info[4] = will_end ? 1.0f : 0.0f;
	node_info[5] = 0.0f;

	return node_info;
}

/**
 * @brief Valid node info reported while this node has nothing to play.
 *
 * Returned while the tree, the animator, the sprite or the current flipbook
 * animation cannot be resolved - for example during the first frames of a
 * scene, before those nodes are wired up. It neither advances nor ends the
 * node, so processing resumes as soon as the inputs exist.
 */
PackedFloat32Array make_idle_node_info() {
	return make_node_info(0.0, 0.0, 0.0, false, false);
}

}	 // namespace

AnimationTree* FFlipbookNode::compute_animation_tree() const {
	return cast_to<AnimationTree>(ObjectDB::get_instance(tree_id));
}

Ref<AnimationNodeStateMachinePlayback> FFlipbookNode::compute_playback() {
	const auto* animation_tree = get_animation_tree();
	if (animation_tree == nullptr) {
		return Ref<AnimationNodeStateMachinePlayback>{ nullptr };
	}

	return animation_tree->get("parameters/playback");
}

AnimationTree* FFlipbookNode::get_animation_tree() {
	if (const uint64_t new_tree_id = get_processing_animation_tree_instance_id(); new_tree_id != tree_id || !opt_animation_tree.has_value()) {
		tree_id = new_tree_id;
		opt_animation_tree = compute_animation_tree();
		opt_playback.reset();
	}

	return opt_animation_tree.value();
}

Ref<AnimationNodeStateMachinePlayback> FFlipbookNode::get_playback() {
	if (opt_playback.has_value()) {
		return opt_playback.value();
	}

	const Ref<AnimationNodeStateMachinePlayback> playback = compute_playback();
	if (playback.is_valid()) {
		opt_playback = playback;
	}

	return playback;
}

double FFlipbookNode::get_animation_duration(const Ref<SpriteFrames>& frames, const StringName& name, double speed_scale) {
	if (frames.is_null() || !frames->has_animation(name)) {
		return 0.0;
	}
	const int frame_count = frames->get_frame_count(name);
	const double fps = frames->get_animation_speed(name);

	double relative_duration_sum = 0.0;
	for (int i = 0; i < frame_count; ++i) {
		relative_duration_sum += frames->get_frame_duration(name, i);
	}

	return relative_duration_sum / fps / speed_scale;
}

void FFlipbookNode::_bind_methods() {
}

PackedFloat32Array FFlipbookNode::_process_animation_node(const PackedFloat64Array& playback_info, bool test_only) {
	const auto* animation_tree = get_animation_tree();
	if (animation_tree == nullptr) {
		print_error("cannot get animation tree.");
		return make_idle_node_info();
	}

	const auto* animator = cast_to<FAnimator>(animation_tree->get_parent());
	if (animator == nullptr) {
		print_error("cannot get animator.");
		return make_idle_node_info();
	}
	auto* sprite = animator->get_linked_sprite();
	if (sprite == nullptr) {
		print_error("cannot get animated sprite.");
		return make_idle_node_info();
	}

	const Ref<SpriteFrames> frames = sprite->get_sprite_frames();
	if (frames.is_null()) {
		print_error("cannot get sprite frames.");
		return make_idle_node_info();
	}

	const Ref<AnimationNodeStateMachinePlayback> playback = get_playback();
	const StringName name = playback.is_null() ? "" : playback->get_current_node();
	if (name.is_empty() || !frames->has_animation(name)) {
		print_error("invalid animation name");
		return make_idle_node_info();
	}

	const bool loop = frames->get_animation_loop_mode(name);
	const double duration = get_animation_duration(frames, name, sprite->get_speed_scale());

	const double time = playback_info[0];
	const double delta = playback_info[1];
	const bool seeked = playback_info[4] > 0.0;
	const bool external_seeking = playback_info[5] > 0.0;

	const double previous_position = get_parameter("current_position");

	double output_delta = delta;
	double position;
	if (loop) {
		position = Math::fposmod(time, duration);
	}
	else {
		position = Math::clamp(time, 0.0, duration);
		if (previous_position >= duration && time >= duration) {
			output_delta = 0.0;
		}
	}

	const bool will_end = time >= duration;

	if (!test_only) {
		const bool restarting = seeked && !external_seeking && Math::is_zero_approx(time);

		// change animation || restart
		if (const bool animation_changed = sprite->get_animation() != name; animation_changed || restarting) {
			sprite->set_animation(name);
			sprite->set_frame_and_progress(0, 0.0f);
			sprite->play(name);
		}
		else if (!sprite->is_playing() && (loop || position < duration)) {	// resume || loop
			sprite->play();
		}

		// finished
		if (!loop && position >= duration) {
			if (const int frame_count = frames->get_frame_count(name); frame_count > 0) {
				sprite->set_frame_and_progress(frame_count - 1, 1.0f);
			}

			sprite->pause();
		}
	}

	return make_node_info(duration, position, output_delta, loop, will_end);
}

}	 //namespace fragile::framework::animation
