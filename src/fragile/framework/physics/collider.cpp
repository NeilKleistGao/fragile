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

bool FCollider::has_collider_contact(uint64_t collider_id) const {
	for (const auto& p : colliding_colliders) {
		if (p.key.collider_id == collider_id) {
			return true;
		}
	}
	return false;
}

void FCollider::begin_collision_step() {
	for (const auto& p : colliding_colliders) {
		colliding_colliders[p.key] += 1;
	}
}

void FCollider::record_collisions(FActor* actor, const TypedArray<FHitResult>& contacts) {
	const uint64_t self_id = get_instance_id();
	const uint64_t actor_id = actor != nullptr ? actor->get_instance_id() : 0;
	for (const auto& contact : contacts) {
		const Ref<FHitResult> hit = contact;
		if (hit.is_null()) {
			continue;
		}
		if (auto* collider = hit->get_hit_collider(); collider != nullptr) {
			TileMapLayer* layer = hit->get_hit_layer();
			const uint64_t collider_id = collider->get_instance_id();
			const uint64_t layer_id = layer != nullptr ? layer->get_instance_id() : 0;
			const ContactKey key{ collider_id, layer_id };
			if (!colliding_colliders.has(key)) {
				// FShapeCollider signals take only an FActor (no TileMapLayer), so skip
				// re-emitting on self if another layer of the same FTileCollider is already in contact.
				const bool already_tracked_on_self = has_collider_contact(collider_id);
				// Only shape colliders (layer_id == 0) sweep and track contacts; if the partner
				// already tracks us, it already emitted begun on both sides for this pair.
				const bool reverse_active = layer_id == 0 && collider->colliding_colliders.has(ContactKey{ self_id, 0 });
				colliding_colliders.insert(key, 0);

				if (!reverse_active) {
					FActor* other_actor = collider->get_actor();
					const uint64_t other_actor_id = other_actor != nullptr ? other_actor->get_instance_id() : 0;
					if (actor != nullptr) {
						collider->emit_actor_collision_signal(actor, true, layer);
					}
					if (!already_tracked_on_self && is_inside_tree() && other_actor_id != 0) {
						if (auto* live_other = cast_to<FActor>(ObjectDB::get_instance(other_actor_id)); live_other != nullptr && live_other->is_inside_tree()) {
							emit_actor_collision_signal(live_other, true, layer);
						}
					}
				}
			}
			else {
				colliding_colliders[key] = 0;
			}
		}
		if (actor_id != 0 && ObjectDB::get_instance(actor_id) == nullptr) {
			actor = nullptr;
		}
	}
}

void FCollider::try_end_collisions(FActor* actor) {
	Vector<ContactKey> dead_keys{};
	for (const auto& p : colliding_colliders) {
		// A zero-length sweep after velocity projection does not mean contact ended.
		if (p.value > 1) {
			dead_keys.push_back(p.key);
		}
	}

	const uint64_t self_id = get_instance_id();
	const uint64_t actor_id = actor != nullptr ? actor->get_instance_id() : 0;
	for (const ContactKey& key : dead_keys) {
		colliding_colliders.erase(key);

		if (auto* collider = cast_to<FCollider>(ObjectDB::get_instance(key.collider_id)); collider != nullptr && collider->is_inside_tree()) {
			// If the partner is still actively tracking contact with us (e.g. we stopped moving
			// while it keeps pushing), the undirected pair is still colliding - defer ended.
			const bool reverse_active = key.layer_id == 0 && collider->colliding_colliders.has(ContactKey{ self_id, 0 });
			if (reverse_active) {
				continue;
			}

			FActor* other_actor = collider->get_actor();
			const uint64_t other_actor_id = other_actor != nullptr ? other_actor->get_instance_id() : 0;
			TileMapLayer* layer = nullptr;
			if (key.layer_id != 0) {
				layer = cast_to<TileMapLayer>(ObjectDB::get_instance(key.layer_id));
				if (layer == nullptr || !layer->is_inside_tree()) {
					layer = nullptr;
				}
			}

			if (key.layer_id == 0 || layer != nullptr) {
				if (actor != nullptr) {
					collider->emit_actor_collision_signal(actor, false, layer);
				}
			}

			// Emit ended on self only once the last remaining layer of this collider has ended.
			if (!has_collider_contact(key.collider_id) && is_inside_tree() && other_actor_id != 0) {
				if (auto* live_other = cast_to<FActor>(ObjectDB::get_instance(other_actor_id)); live_other != nullptr && live_other->is_inside_tree()) {
					emit_actor_collision_signal(live_other, false, layer);
				}
			}
		}

		if (actor_id != 0 && ObjectDB::get_instance(actor_id) == nullptr) {
			actor = nullptr;
		}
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

TypedArray<FHitResult> FCollider::sweep_aabb([[maybe_unused]] const Rect2& aabb, [[maybe_unused]] const Vector2& delta, [[maybe_unused]] uint32_t mask) const {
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
