#ifndef __FRAGILE_PHYSICS_WORLD_H__
#define __FRAGILE_PHYSICS_WORLD_H__

#include "fragile/framework/physics/collider.h"
#include "fragile/framework/physics/hit_result.h"
#include "fragile/global.h"
#include "fragile/interface/interfaces.h"
#include "fragile/interface/singleton.h"

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/templates/vector.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace fragile::framework::physics {

class FPhysicsWorld : public Node, IMPLEMENTS(ISingleton<FPhysicsWorld>) {
	GDCLASS(FPhysicsWorld, Node);

private:
	TypedArray<uint64_t> colliders{};
	HashMap<uint64_t, int64_t> collider_indices{};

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
	 * Walks all registered in-tree colliders and appends every non-empty
	 * hit_segment() result. Freed or out-of-tree colliders are skipped.
	 *
	 * @param from Global-space start of the segment.
	 * @param to Global-space end of the segment.
	 * @param mask Collision layers the query is interested in.
	 * @return All hit results; empty when none hit.
	 */
	[[nodiscard]] TypedArray<FHitResult> hit_all(const Vector2& from, const Vector2& to, uint32_t mask) const;

	/**
	 * @brief Sweeps @p aabb by @p delta against every registered in-tree collider.
	 *
	 * @param aabb Global-space starting rectangle to sweep.
	 * @param delta Global-space displacement vector.
	 * @param mask Collision layers the query is interested in.
	 * @param exclude Optional collider to skip (typically the moving collider itself).
	 * @return All hit results; empty when none hit.
	 */
	[[nodiscard]] TypedArray<FHitResult> sweep_aabb(const Rect2& aabb, const Vector2& delta, uint32_t mask, const FCollider* exclude = nullptr) const;

	[[nodiscard]] Vector<OverlapResult> detect_all(const Rect2& aabb, uint32_t mask) const;

	void register_collider(const FCollider& collider);
	void unregister_collider(const FCollider& collider);
};

}	 // namespace fragile::framework::physics

#endif	// __FRAGILE_PHYSICS_WORLD_H__
