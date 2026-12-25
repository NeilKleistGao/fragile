#include "fragile/framework/physics/collider.h"

#include "fragile/framework/physics/physics_world.h"
#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"

namespace fragile::framework::physics {

void FCollider::_bind_methods() {
	BIND_ENUM_CONSTANT(NO_COLLISION);
	BIND_ENUM_CONSTANT(QUERY_ONLY);
	BIND_ENUM_CONSTANT(COLLISION_ONLY);
	BIND_ENUM_CONSTANT(QUERY_AND_COLLISION);

	ADD_ENUM_PROPERTY(FCollider, collision_mode, "mode", "NoCollision,QueryOnly,CollisionOnly,QueryAndCollision");

	ADD_PHYSICS2D_PROPERTY(FCollider, collision_layer, "layer");
	ADD_PHYSICS2D_PROPERTY(FCollider, collision_mask, "mask");
}

void FCollider::begin_collision_step() {
	for (const auto& p : colliding_colliders) {
		colliding_colliders[p.key] += 1;
	}
}

void FCollider::record_collisions(FActor* actor, const TypedArray<FHitResult>& contacts) {
	for (const auto& contact : contacts) {
		const Ref<FHitResult> hit = contact;
		if (hit.is_null()) {
			continue;
		}
		if (auto* collider = hit->get_hit_collider(); collider != nullptr) {
			TileMapLayer* layer = hit->get_hit_layer();
			const ContactKey key{
				collider->get_instance_id(),
				layer != nullptr ? layer->get_instance_id() : 0,
			};
			if (!colliding_colliders.has(key)) {
				colliding_colliders.insert(key, 0);
				collider->emit_actor_collision_signal(actor, true, layer);
			}
			else {
				colliding_colliders[key] = 0;
			}
		}
	}
}

void FCollider::try_end_collisions(FActor* actor) {
	Vector<ContactKey> dead_keys{};
	for (const auto& p : colliding_colliders) {
		// A zero-length sweep after velocity projection does not mean contact ended.
		if (p.value > 1) {
			if (auto* collider = cast_to<FCollider>(ObjectDB::get_instance(p.key.collider_id)); collider != nullptr && collider->is_inside_tree()) {
				if (p.key.layer_id != 0) {
					if (auto* layer = cast_to<TileMapLayer>(ObjectDB::get_instance(p.key.layer_id)); layer != nullptr && layer->is_inside_tree()) {
						collider->emit_actor_collision_signal(actor, false, layer);
					}
				}
				else {
					collider->emit_actor_collision_signal(actor, false, nullptr);
				}
			}

			dead_keys.push_back(p.key);
		}
	}

	for (const ContactKey& key : dead_keys) {
		colliding_colliders.erase(key);
	}
}

void FCollider::try_enter_areas(FActor* actor, const Rect2& rect) {
	for (const auto& p : entered_areas) {
		entered_areas[p.key] = false;
	}

	if (const auto* pw = FPhysicsWorld::get_singleton(); pw != nullptr) {
		const auto areas = pw->detect_all(rect, collision_mask);
		for (const auto& hit : areas) {
			if (hit.collider != nullptr) {
				const ContactKey key{
					hit.collider->get_instance_id(),
					hit.layer != nullptr ? hit.layer->get_instance_id() : 0,
				};
				if (!entered_areas.has(key)) {
					entered_areas.insert(key, true);
					hit.collider->emit_actor_entered_signal(actor, true, hit.layer);
				}
				else {
					entered_areas[key] = true;
				}
			}
		}
	}

	Vector<ContactKey> dead_keys{};
	for (const auto& p : entered_areas) {
		if (!p.value) {
			if (auto* area = cast_to<FCollider>(ObjectDB::get_instance(p.key.collider_id)); area != nullptr && area->is_inside_tree()) {
				if (p.key.layer_id != 0) {
					if (auto* layer = cast_to<TileMapLayer>(ObjectDB::get_instance(p.key.layer_id)); layer != nullptr && layer->is_inside_tree()) {
						area->emit_actor_entered_signal(actor, false, layer);
					}
				}
				else {
					area->emit_actor_entered_signal(actor, false, nullptr);
				}
			}

			dead_keys.push_back(p.key);
		}
	}

	for (const ContactKey& key : dead_keys) {
		entered_areas.erase(key);
	}
}

void FCollider::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			FRAGILE_RUNTIME_API;
			if (auto* pw = FPhysicsWorld::get_singleton(); pw != nullptr) {
				pw->register_collider(*this);
			}
		} break;
		case NOTIFICATION_EXIT_TREE: {
			entered_areas.clear();
			colliding_colliders.clear();

			FRAGILE_RUNTIME_API;
			if (auto* pw = FPhysicsWorld::get_singleton(); pw != nullptr) {
				pw->unregister_collider(*this);
			}
		} break;
		case NOTIFICATION_PREDELETE: {
			if (auto* pw = FPhysicsWorld::get_singleton(); pw != nullptr) {
				pw->unregister_collider(*this);
			}
		} break;
	}
}

TypedArray<FHitResult> FCollider::hit_segment([[maybe_unused]] const Vector2& from, [[maybe_unused]] const Vector2& to, [[maybe_unused]] uint32_t mask) const {
	return {};
}

Vector<OverlapResult> FCollider::detect_aabb([[maybe_unused]] const Rect2& aabb, [[maybe_unused]] uint32_t mask) const {
	return {};
}

void FCollider::emit_actor_entered_signal([[maybe_unused]] FActor* actor, [[maybe_unused]] bool is_entered, [[maybe_unused]] TileMapLayer* layer) {
}

void FCollider::emit_actor_collision_signal([[maybe_unused]] FActor* actor, [[maybe_unused]] bool is_begun, [[maybe_unused]] TileMapLayer* layer) {
}

}	 // namespace fragile::framework::physics
