#ifndef __FRAGILE_FLIPBOOK_STATE_H__
#define __FRAGILE_FLIPBOOK_STATE_H__

#include "flipbook_node.h"

#include <godot_cpp/classes/animated_sprite2d.hpp>
#include <godot_cpp/classes/animation_node_blend_tree.hpp>

namespace fragile::framework::animation {

/**
 * @brief A single flipbook state for an animation state machine.
 *
 * A blend tree with fixed content: one FFlipbookNode named "flipbook node"
 * wired straight to the output, so while the state is active the linked
 * sprite plays the SpriteFrames animation named after the state machine's
 * current node. Meant to be dropped into an AnimationNodeStateMachine, for
 * example the one held by an FAnimator, and stored in .tres resources.
 *
 * The fixed graph is rebuilt after loading instead of being stored verbatim:
 * the fixed output link collides with the stored one when a saved resource
 * is loaded, so _set() intercepts the stored node and connection properties
 * and replays them through restore_graph().
 */
class FFlipbookState : public AnimationNodeBlendTree {
	GDCLASS(FFlipbookState, AnimationNodeBlendTree)
private:
	/** @brief SpriteFrames animation this state plays on the linked sprite. */
	StringName animation_name{};

	/** @brief Fixed name of the flipbook node inside this blend tree. */
	const StringName node_name{ "flipbook node" };

	/**
	 * @brief The flipbook node wired to the output; owned by this blend tree.
	 *
	 * Instantiated by restore_graph(), which rebuilds the fixed graph
	 * whenever it is missing.
	 */
	Ref<FFlipbookNode> flipbook_node{};

	/**
	 * @brief Rebuilds the fixed graph when the flipbook node is missing.
	 *
	 * Adds @c flipbook_node - instantiating a fresh one when the loaded
	 * reference is null - and connects it to the output. A no-op when the
	 * node is already part of this blend tree.
	 */
	void restore_graph();

protected:
	static void _bind_methods();

public:
	/**
	 * @brief Builds the fixed one-node graph through restore_graph().
	 *
	 * The logic cannot move into a NOTIFICATION_READY case: FFlipbookState is
	 * a Resource, and the ready notification is only delivered to nodes in
	 * the scene tree.
	 */
	FFlipbookState();

	bool _set(const StringName& p_name, const Variant& p_value);

	bool _get(const StringName& p_name, Variant& r_ret) const;

	/**
	 * @brief Sets the SpriteFrames animation this state plays.
	 *
	 * Forwards @p name to the flipbook node so the two never disagree.
	 *
	 * @param name Animation name on the linked sprite's SpriteFrames.
	 */
	void set_animation_name(const StringName& name);

	/** @brief Returns the SpriteFrames animation this state plays. */
	[[nodiscard]] StringName get_animation_name() const { return animation_name; }
};

}	 // namespace fragile::framework::animation

#endif	// __FRAGILE_FLIPBOOK_STATE_H__
