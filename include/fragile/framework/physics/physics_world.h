#ifndef __FRAGILE_PHYSICS_WORLD_H__
#define __FRAGILE_PHYSICS_WORLD_H__

#include "../../global.h"
#include "collider.h"
#include "fragile/interface/interfaces.h"
#include "fragile/interface/singleton.h"
#include "hit_result.h"

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/typed_array.hpp>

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
	 * @brief Returns every collidable actor hit by a segment query.
	 *
	 * Walks all registered colliders in insertion order and appends every
	 * non-empty hit_segment() result. Freed colliders still listed are skipped.
	 *
	 * @param from Global-space start of the segment.
	 * @param to Global-space end of the segment.
	 * @param mask Collision layers the query is interested in.
	 * @return All hit results in collider registration order; empty when none hit.
	 */
	[[nodiscard]] TypedArray<FHitResult> hit_all(const Vector2& from, const Vector2& to, uint32_t mask) const;

	[[nodiscard]] Array detect_all(const Rect2& aabb, uint32_t mask) const;

	void register_collider(const FCollider* collider) { colliders.append(collider); }
	void unregister_collider(const FCollider* collider);
};

}	 // namespace fragile::framework::physics

#endif	// __FRAGILE_PHYSICS_WORLD_H__
