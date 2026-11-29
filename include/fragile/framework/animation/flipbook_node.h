#ifndef __FRAGILE_FLIPBOOK_NODE_H__
#define __FRAGILE_FLIPBOOK_NODE_H__

#include "fragile/global.h"

#include <godot_cpp/classes/animation_node_extension.hpp>
#include <godot_cpp/classes/sprite_frames.hpp>

namespace fragile::framework::animation {

class FFlipbookNode : public AnimationNodeExtension {
	GDCLASS(FFlipbookNode, AnimationNodeExtension)

private:
	static double get_animation_duration(const Ref<SpriteFrames>& frames, const StringName& name, double speed_scale);

protected:
	static void _bind_methods();

public:
	PackedFloat32Array _process_animation_node(const PackedFloat64Array& playback_info, bool test_only) override;
};

}	 // namespace fragile::framework::animation

#endif	// __FRAGILE_FLIPBOOK_NODE_H__
