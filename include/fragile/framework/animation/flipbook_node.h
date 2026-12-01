#ifndef __FRAGILE_FLIPBOOK_NODE_H__
#define __FRAGILE_FLIPBOOK_NODE_H__

#include "fragile/global.h"

#include <godot_cpp/classes/animation_node_extension.hpp>
#include <godot_cpp/classes/animation_node_state_machine_playback.hpp>
#include <godot_cpp/classes/animation_tree.hpp>
#include <godot_cpp/classes/sprite_frames.hpp>
#include <optional>

namespace fragile::framework::animation {

/**
 * @brief Animation tree node that plays a SpriteFrames flipbook on a sprite.
 *
 * A fixed-content AnimationNodeExtension: it reads the animation tree's
 * current state machine node, treats its name as a SpriteFrames animation,
 * and drives the AnimatedSprite2D linked to the tree's FAnimator parent -
 * starting, resuming, looping or pausing the flipbook so the displayed frame
 * matches the tree's playback position. The animation's duration is
 * recomputed from the SpriteFrames every frame, so edited frame timings are
 * picked up without rebuilding the graph.
 *
 * Processing is defensive: while the node cannot resolve its tree, animator,
 * sprite or flipbook animation it reports an idle, valid node info instead of
 * failing, so a node that is processed before it is wired up (or a tree that
 * outlives its sprite) never errors.
 */
class FFlipbookNode : public AnimationNodeExtension {
	GDCLASS(FFlipbookNode, AnimationNodeExtension)

private:
	/**
	 * @brief SpriteFrames animation this node plays; empty until set.
	 *
	 * Assigned through set_animation_name() - FFlipbookState forwards its
	 * own animation name here - and driven onto the linked sprite's
	 * SpriteFrames.
	 */
	StringName animation_name{};

	/**
	 * @brief Instance ID of the animation tree the caches were resolved for.
	 *
	 * Refreshed by get_animation_tree() from the tree that currently
	 * processes this node; when it changes, the cached tree and playback are
	 * re-resolved so a node that moved to another tree never keeps stale
	 * handles. 0 before the first lookup.
	 */
	uint64_t tree_id{ 0 };

	/** @brief Tree cached for @c tree_id; a failed lookup is never cached. */
	std::optional<AnimationTree*> opt_animation_tree{ std::nullopt };

	/** @brief Playback cached for @c tree_id; a failed lookup is never cached. */
	std::optional<Ref<AnimationNodeStateMachinePlayback>> opt_playback{ std::nullopt };

	/**
	 * @brief Resolves the tree registered under @c tree_id in the ObjectDB.
	 *
	 * A pure lookup that leaves the caches untouched; @c nullptr when the
	 * tree has already been freed.
	 */
	[[nodiscard]] AnimationTree* compute_animation_tree() const;

	/**
	 * @brief Resolves the state machine playback of the current tree.
	 *
	 * Reads the @c parameters/playback property through
	 * get_animation_tree(); @c nullptr when there is no tree or it holds no
	 * state machine playback. Does not touch the cache - get_playback()
	 * stores successful lookups.
	 */
	[[nodiscard]] Ref<AnimationNodeStateMachinePlayback> compute_playback();

	/**
	 * @brief Returns the tree that drives this node, re-resolving on change.
	 *
	 * Refreshes @c tree_id and the caches whenever the processing tree
	 * differs from the cached one (or nothing was resolved yet).
	 *
	 * @return The driving animation tree, or @c nullptr when none exists.
	 */
	[[nodiscard]] AnimationTree* get_animation_tree();

	/**
	 * @brief Returns the state machine playback of the driving tree.
	 *
	 * Successful lookups are cached; failed ones are not, so a playback
	 * that appears later is picked up by the next call.
	 *
	 * @return The playback, or @c nullptr when the tree has none.
	 */
	[[nodiscard]] Ref<AnimationNodeStateMachinePlayback> get_playback();

	/**
	 * @brief Returns how long one flipbook animation lasts on screen.
	 *
	 * Computed from the SpriteFrames as the sum of the frame durations
	 * divided by the animation's FPS and @p speed_scale, matching the
	 * playback rate of AnimatedSprite2D.
	 *
	 * @param frames SpriteFrames holding the animation.
	 * @param name Animation to measure.
	 * @param speed_scale Sprite speed scale applied on top of the animation FPS.
	 * @return The duration in seconds, or 0.0 when @p frames is null, has
	 *         no animation named @p name, or its timing cannot produce a
	 *         finite positive duration.
	 */
	static double get_animation_duration(const Ref<SpriteFrames>& frames, const StringName& name, double speed_scale);

protected:
	static void _bind_methods();

public:
	PackedFloat32Array _process_animation_node(const PackedFloat64Array& playback_info, bool test_only) override;

	/**
	 * @brief Sets the SpriteFrames animation this node plays.
	 *
	 * @param name Animation name on the linked sprite's SpriteFrames.
	 */
	void set_animation_name(const StringName& name) { animation_name = name; }
};

}	 // namespace fragile::framework::animation

#endif	// __FRAGILE_FLIPBOOK_NODE_H__
