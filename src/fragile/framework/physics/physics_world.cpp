#include "fragile/framework/physics/physics_world.h"

#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"

namespace fragile::framework::physics {

void FPhysicsWorld::_bind_methods() {
	ADD_METHOD(FPhysicsWorld, attach_to_tree);
}

void FPhysicsWorld::attach_to_tree() {
	ATTACH_TO_TREE("PhysicsWorld");
}

void FPhysicsWorld::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_PREDELETE: {
			colliders.clear();
			collider_indices.clear();
			predelete("PhysicsWorld");
		} break;
	}
}

FPhysicsWorld* FPhysicsWorld::get_singleton() {
	const Engine* engine = Engine::get_singleton();
	// Registered by initialize_fragile_module() and unregistered when the node
	// is torn down (the scene tree owns it at runtime). Check first: asking for
	// a missing singleton name logs an engine error.
	if (engine == nullptr || !engine->has_singleton("PhysicsWorld")) {
		return nullptr;
	}

	return cast_to<FPhysicsWorld>(engine->get_singleton("PhysicsWorld"));
}

TypedArray<FHitResult> FPhysicsWorld::hit_all(const Vector2& from, const Vector2& to, uint32_t mask) const {
	TypedArray<FHitResult> results;
	// TODO: wipe out invisible ones (outside the screen)
	for (const uint64_t id : colliders) {
		if (const auto* collider = cast_to<FCollider>(ObjectDB::get_instance(id)); collider != nullptr && collider->is_inside_tree()) {
			const auto hits = collider->hit_segment(from, to, mask);
			for (const auto& res : hits) {
				results.push_back(res);
			}
		}
	}

	return results;
}

TypedArray<FHitResult> FPhysicsWorld::sweep_aabb(const Rect2& aabb, const Vector2& delta, uint32_t mask, const FCollider* exclude) const {
	TypedArray<FHitResult> results;
	// TODO: wipe out invisible ones (outside the screen)
	for (const uint64_t id : colliders) {
		if (const auto* collider = cast_to<FCollider>(ObjectDB::get_instance(id)); collider != nullptr && collider != exclude && collider->is_inside_tree()) {
			const auto hits = collider->sweep_aabb(aabb, delta, mask);
			for (const auto& res : hits) {
				results.push_back(res);
			}
		}
	}

	return results;
}

Vector<OverlapResult> FPhysicsWorld::detect_all(const Rect2& aabb, uint32_t mask) const {
	Vector<OverlapResult> results;
	// TODO: wipe out invisible ones (outside the screen)
	for (const uint64_t id : colliders) {
		if (const auto* collider = cast_to<FCollider>(ObjectDB::get_instance(id)); collider != nullptr && collider->is_inside_tree()) {
			const auto overlaps = collider->detect_aabb(aabb, mask);
			for (const auto& hit : overlaps) {
				results.push_back(hit);
			}
		}
	}

	return results;
}

void FPhysicsWorld::register_collider(const FCollider& collider) {
	const uint64_t id = collider.get_instance_id();
	if (collider_indices.has(id)) {
		return;
	}

	collider_indices.insert(id, colliders.size());
	colliders.push_back(id);
}

void FPhysicsWorld::unregister_collider(const FCollider& collider) {
	const uint64_t id = collider.get_instance_id();
	const auto it = collider_indices.find(id);
	if (it == collider_indices.end()) {
		return;
	}

	const int64_t index = it->value;
	const int64_t last_index = colliders.size() - 1;
	if (index != last_index) {
		const uint64_t last_id = colliders[last_index];
		colliders[index] = last_id;
		collider_indices[last_id] = index;
	}

	colliders.pop_back();
	collider_indices.erase(id);
}

}	 // namespace fragile::framework::physics
