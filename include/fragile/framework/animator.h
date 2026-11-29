#ifndef __FRAGILE_ANIMATOR_H__
#define __FRAGILE_ANIMATOR_H__

#include "animation/flipbook_state.h"
#include "info.h"

#include <godot_cpp/classes/animation_tree.hpp>

namespace fragile::framework {

class FAnimator : public FInfo {
	GDCLASS(FAnimator, FInfo)
private:
	AnimationTree* animation_tree;

protected:
	static void _bind_methods();

	void _notification(int p_what);

public:
	void _ready() override;
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_ANIMATOR_H__
