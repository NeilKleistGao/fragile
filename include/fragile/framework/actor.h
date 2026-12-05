#ifndef __FRAGILE_FRAMEWORK_ACTOR_H__
#define __FRAGILE_FRAMEWORK_ACTOR_H__

#include "fragile/global.h"
#include "fragile/interface/collidable.h"
#include "fragile/interface/interfaces.h"

#include <godot_cpp/classes/node2d.hpp>

namespace fragile::framework {
namespace physics {
class FAABB;
}

/**
 * @brief Base class for objects that can be placed or spawned in a level.
 *
 * Mirrors Unreal Engine's AActor: the basic building block of the game
 * world. An actor lives inside an FLevel and can be spawned at runtime by
 * class name (FLevel::spawn_actor).
 */
class FActor : public Node2D, IMPLEMENTS(ICollidable) {
	GDCLASS(FActor, Node2D)

private:
	uint32_t collision_layer{ 0 };

	uint32_t collision_mask{ 0 };

protected:
	static void _bind_methods();

public:
	void set_collision_layer(uint32_t layer) { collision_layer = layer; }
	[[nodiscard]] uint32_t get_collision_layer() const { return collision_layer; }

	void set_collision_mask(uint32_t mask) { collision_mask = mask; }
	[[nodiscard]] uint32_t get_collision_mask() const { return collision_mask; }

	Ref<physics::FHitResult> hit_point(const Vector2& point, uint32_t mask) override;

	physics::FAABB* get_aabb() const;
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_FRAMEWORK_ACTOR_H__
