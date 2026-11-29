#ifndef __FRAGILE_FLIPBOOK_STATE_H__
#define __FRAGILE_FLIPBOOK_STATE_H__

#include "flipbook_node.h"

#include <godot_cpp/classes/animated_sprite2d.hpp>
#include <godot_cpp/classes/animation_node_blend_tree.hpp>

namespace fragile::framework::animation {

class FFlipbookState : public AnimationNodeBlendTree {
	GDCLASS(FFlipbookState, AnimationNodeBlendTree)
private:
	const StringName node_name{ "flipbook node" };

	StringName animation_name{};
	AnimatedSprite2D* sprite{ nullptr };

	Ref<FFlipbookNode> flipbook_node{};

	void restore_graph();

protected:
	static void _bind_methods();

public:
	FFlipbookState();

	bool _set(const StringName& p_name, const Variant& p_value);

	void set_animation_name(const StringName& name);
	[[nodiscard]] StringName get_animation_name() const { return animation_name; }
};

}	 // namespace fragile::framework::animation

#endif	// __FRAGILE_FLIPBOOK_STATE_H__
