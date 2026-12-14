#ifndef __FRAGILE_PHYSICS_WORLD_H__
#define __FRAGILE_PHYSICS_WORLD_H__

#include "../../global.h"
#include "collider.h"
#include "fragile/interface/interfaces.h"
#include "fragile/interface/singleton.h"
#include "hit_result.h"

#include <godot_cpp/classes/node.hpp>

namespace fragile::framework::physics {

class FPhysicsWorld : public Node, IMPLEMENTS(ISingleton<FPhysicsWorld>) {
	GDCLASS(FPhysicsWorld, Node);

private:
	Array colliders{};

protected:
	static void _bind_methods();

public:
	/**
	 * @brief Parents the singleton under the scene tree root.
	 *
	 * Called deferred by initialize_fragile_module(): the SceneTree is created
	 * after MODULE_INITIALIZATION_LEVEL_SCENE, so it cannot be joined during
	 * module initialization. Runtime only - in the editor the dispatcher has
	 * nothing to do and would just consume editor input. Idempotent, so calling
	 * it again once attached is harmless.
	 */
	void attach_to_tree();

	void _notification(int p_what);

	static FPhysicsWorld* get_singleton();

	/**
	 * @brief Returns the first collidable actor hit by a point query.
	 *
	 * Walks the registered actors in insertion order and asks each actor
	 * whose can_be_collided() is true for hit_point(); the first hit wins.
	 * Freed actors still listed are skipped. Actors outside the screen are
	 * not culled yet.
	 *
	 * @param point Global-space point to test.
	 * @param mask Collision layers the query is interested in.
	 * @return The first hit result, or an empty Ref when no actor is hit.
	 */
	[[nodiscard]] Ref<FHitResult> hit_first(const Vector2& point, uint32_t mask) const;

	/**
	 * @brief Returns the first collidable actor hit by a segment query.
	 *
	 * The segment counterpart of the point overload above: walks the
	 * registered actors in insertion order and asks each actor whose
	 * can_be_collided() is true for hit_segment(); the first hit wins.
	 * Freed actors still listed are skipped. Actors outside the screen are
	 * not culled yet.
	 *
	 * @param from Global-space start of the segment.
	 * @param to Global-space end of the segment.
	 * @param mask Collision layers the query is interested in.
	 * @return The first hit result, or an empty Ref when no actor is hit.
	 */
	[[nodiscard]] Ref<FHitResult> hit_first(const Vector2& from, const Vector2& to, uint32_t mask) const;
	// TODO: overload

	void register_collider(const FCollider* collider) { colliders.append(collider); }
	void unregister_collider(const FCollider* collider);
};

}	 // namespace fragile::framework::physics

#endif	// __FRAGILE_PHYSICS_WORLD_H__
