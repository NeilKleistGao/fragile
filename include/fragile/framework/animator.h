#ifndef __FRAGILE_ANIMATOR_H__
#define __FRAGILE_ANIMATOR_H__

#include "animation/flipbook_state.h"
#include "info.h"

#include <godot_cpp/classes/animation_tree.hpp>

namespace fragile::framework {

class FAnimator : public FInfo {
	GDCLASS(FAnimator, FInfo)

private:
	AnimatedSprite2D* linked_sprite{ nullptr };

protected:
	static void _bind_methods();

public:
	void _ready() override;

	void set_linked_sprite(AnimatedSprite2D* sprite) { linked_sprite = sprite; }
	[[nodiscard]] AnimatedSprite2D* get_linked_sprite() const { return linked_sprite; }
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_ANIMATOR_H__
