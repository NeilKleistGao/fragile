#include "fragile/framework/animation/flipbook_node.h"

#include "fragile/framework/animator.h"

#include <godot_cpp/classes/sprite_frames.hpp>

namespace fragile::framework::animation {

uint64_t FFlipbookNode::compute_tree_id() const {
	return get_processing_animation_tree_instance_id();
}

AnimationTree* FFlipbookNode::compute_animation_tree() const {
	const uint64_t tree_id = get_processing_animation_tree_instance_id();
	return cast_to<AnimationTree>(ObjectDB::get_instance(tree_id));
}

Ref<AnimationNodeStateMachinePlayback> FFlipbookNode::compute_playback() {
	const auto* animation_tree = get_animation_tree();
	if (animation_tree == nullptr) {
		return Ref<AnimationNodeStateMachinePlayback>{nullptr};
	}

	return animation_tree->get("parameters/playback");
}

uint64_t FFlipbookNode::get_tree_id() {
	if (!opt_tree_id.has_value()) {
		opt_tree_id = compute_tree_id();
	}

	return opt_tree_id.value();
}

AnimationTree* FFlipbookNode::get_animation_tree() {
	if (!opt_animation_tree.has_value()) {
		opt_animation_tree = compute_animation_tree();
	}

	return opt_animation_tree.value();
}

Ref<AnimationNodeStateMachinePlayback> FFlipbookNode::get_playback() {
	if (!opt_playback.has_value()) {
		opt_playback = compute_playback();
	}

	return opt_playback.value();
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
		return AnimationNodeExtension::_process_animation_node(playback_info, test_only);
	}
	const Ref<AnimationNodeStateMachinePlayback> playback = get_playback();
	const StringName name = playback.is_null() ? "" : playback->get_current_node();
	const auto* animator = cast_to<FAnimator>(animation_tree->get_parent());
	if (animator == nullptr) {
		return AnimationNodeExtension::_process_animation_node(playback_info, test_only);
	}
	auto* sprite = animator->get_linked_sprite();
	if (sprite == nullptr) {
		return AnimationNodeExtension::_process_animation_node(playback_info, test_only);
	}
	const auto& frames = sprite->get_sprite_frames();

	const bool loop = frames->get_animation_loop_mode(name);
	const double duration = get_animation_duration(frames, name, sprite->get_speed_scale());

	const double time = playback_info[0];
	const double delta = playback_info[1];
	const bool seeked = playback_info[4] > 0.0;
	const bool external_seeking = playback_info[5] > 0.0;

	const double raw_position = time;

	const double previous_position = get_parameter("current_position");

	double output_delta = delta;
	double position;

	if (loop) {
		position = Math::fposmod(raw_position, duration);
	}
	else {
		position = Math::clamp(raw_position, 0.0, duration);
		if (previous_position >= duration && raw_position >= duration) {
			output_delta = 0.0;
		}
	}

	const bool will_end = raw_position >= duration;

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

	PackedFloat32Array node_info;
	node_info.resize(6);

	node_info[0] = static_cast<float>(duration);
	node_info[1] = static_cast<float>(position);
	node_info[2] = static_cast<float>(output_delta);
	node_info[3] = static_cast<float>(loop ? (Animation::LOOP_LINEAR) : Animation::LOOP_NONE);
	node_info[4] = will_end ? 1.0f : 0.0f;
	node_info[5] = 0.0f;

	return node_info;
}

}	 //namespace fragile::framework::animation
