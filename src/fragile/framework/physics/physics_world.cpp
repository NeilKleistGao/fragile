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

Ref<FHitResult> FPhysicsWorld::hit_first(const Vector2& point, uint32_t mask) const {
	// TODO: wipe out invisible ones (outside the screen)
	for (const auto& v : colliders) {
		if (auto* collider = cast_to<FCollider>(v.get_validated_object()); collider != nullptr) {
			if (Ref<FHitResult> res = collider->hit_point(point, mask); !res.is_null()) {
				return res;
			}
		}
	}

	return {};
}

Ref<FHitResult> FPhysicsWorld::hit_first(const Vector2& from, const Vector2& to, uint32_t mask) const {
	// TODO: wipe out invisible ones (outside the screen)
	for (const auto& v : colliders) {
		if (auto* collider = cast_to<FCollider>(v.get_validated_object()); collider != nullptr) {
			if (Ref<FHitResult> res = collider->hit_segment(from, to, mask); !res.is_null()) {
				return res;
			}
		}
	}

	return {};
}

void FPhysicsWorld::unregister_collider(const FCollider* collider) {
	for (int i = 0; i < colliders.size(); ++i) {
		if (const auto* c = cast_to<FCollider>(colliders[i].get_validated_object()); c != nullptr && c->get_instance_id() == collider->get_instance_id()) {
			colliders.remove_at(i);
			break;
		}
	}
}

}	 // namespace fragile::framework::physics
