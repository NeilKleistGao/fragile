#ifndef __FRAGILE_FLIPBOOK_STATE_H__
#define __FRAGILE_FLIPBOOK_STATE_H__

#include "flipbook_node.h"
#include "fragile/global.h"

#include <godot_cpp/classes/animation_node_blend_tree.hpp>

namespace fragile::framework::animation {

class FFlipbookState : public AnimationNodeBlendTree {
	GDCLASS(FFlipbookState, AnimationNodeBlendTree)
protected:
	static void _bind_methods();
};

}	 // namespace fragile::framework::animation

#endif	// __FRAGILE_FLIPBOOK_STATE_H__
