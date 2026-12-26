#include "fragile/framework/physics/collider.h"

#include "fragile/framework/physics/physics_world.h"
#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"

namespace fragile::framework::physics {

namespace {
/** @brief Contact separation tolerance matching the 1-pixel movement snap rollback. */
constexpr float CONTACT_TOLERANCE = 1.01f;
}	 // namespace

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
		colliding_colliders[p.key] = false;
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
		if (auto* collider = hit->get_hit_collider(); collider != nullptr && collider->emits_collision_signals()) {
			const uint64_t collider_id = collider->get_instance_id();
			if (!colliding_colliders.has(collider_id)) {
				const bool reverse_active = collider->colliding_colliders.has(self_id);
				colliding_colliders.insert(collider_id, true);

				if (!reverse_active) {
					FActor* other_actor = collider->get_actor();
					const uint64_t other_actor_id = other_actor != nullptr ? other_actor->get_instance_id() : 0;
					if (actor != nullptr) {
						collider->emit_actor_collision_signal(actor, true);
					}
					if (is_inside_tree() && other_actor_id != 0) {
						if (auto* live_other = cast_to<FActor>(ObjectDB::get_instance(other_actor_id)); live_other != nullptr && live_other->is_inside_tree()) {
							emit_actor_collision_signal(live_other, true);
						}
					}
				}
			}
			else {
				colliding_colliders[collider_id] = true;
			}
		}
		if (actor_id != 0 && ObjectDB::get_instance(actor_id) == nullptr) {
			actor = nullptr;
		}
	}
}

void FCollider::try_end_collisions(FActor* actor, const Rect2& self_rect) {
	const bool self_solid = is_inside_tree() && (collision_mode & COLLISION_ONLY) != 0 && self_rect.has_area();
	Vector<uint64_t> dead_ids{};
	for (const auto& p : colliding_colliders) {
		if (p.value) {
			continue;
		}

		if (self_solid) {
			if (const auto* collider = cast_to<FCollider>(ObjectDB::get_instance(p.key));
							collider != nullptr && collider->is_inside_tree() &&
							(collider->get_collision_mode() & COLLISION_ONLY) != 0 &&
							(collider->get_collision_layer() & collision_mask) != 0 &&
							collider->is_within_contact_tolerance(self_rect, CONTACT_TOLERANCE)) {
				continue;
			}
		}

		dead_ids.push_back(p.key);
	}

	const uint64_t self_id = get_instance_id();
	const uint64_t actor_id = actor != nullptr ? actor->get_instance_id() : 0;
	for (const uint64_t collider_id : dead_ids) {
		colliding_colliders.erase(collider_id);

		if (auto* collider = cast_to<FCollider>(ObjectDB::get_instance(collider_id)); collider != nullptr && collider->is_inside_tree()) {
			collider->colliding_colliders.erase(self_id);

			FActor* other_actor = collider->get_actor();
			const uint64_t other_actor_id = other_actor != nullptr ? other_actor->get_instance_id() : 0;
			if (actor != nullptr) {
				collider->emit_actor_collision_signal(actor, false);
			}
			if (is_inside_tree() && other_actor_id != 0) {
				if (auto* live_other = cast_to<FActor>(ObjectDB::get_instance(other_actor_id)); live_other != nullptr && live_other->is_inside_tree()) {
					emit_actor_collision_signal(live_other, false);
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
		for (auto* area : areas) {
			if (area != nullptr) {
				const uint64_t area_id = area->get_instance_id();
				if (!entered_areas.has(area_id)) {
					entered_areas.insert(area_id, true);
					area->emit_actor_entered_signal(actor, true);
				}
				else {
					entered_areas[area_id] = true;
				}
			}
		}
	}

	Vector<uint64_t> dead_ids{};
	for (const auto& p : entered_areas) {
		if (!p.value) {
			if (auto* area = cast_to<FCollider>(ObjectDB::get_instance(p.key)); area != nullptr && area->is_inside_tree()) {
				area->emit_actor_entered_signal(actor, false);
			}

			dead_ids.push_back(p.key);
		}
	}

	for (const uint64_t id : dead_ids) {
		entered_areas.erase(id);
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

Ref<FHitResult> FCollider::hit_segment([[maybe_unused]] const Vector2& from, [[maybe_unused]] const Vector2& to, [[maybe_unused]] uint32_t mask) const {
	return {};
}

Ref<FHitResult> FCollider::sweep_aabb([[maybe_unused]] const Rect2& aabb, [[maybe_unused]] const Vector2& delta, [[maybe_unused]] uint32_t mask) const {
	return {};
}

bool FCollider::detect_aabb([[maybe_unused]] const Rect2& aabb, [[maybe_unused]] uint32_t mask) const {
	return false;
}

bool FCollider::is_within_contact_tolerance([[maybe_unused]] const Rect2& aabb, [[maybe_unused]] float margin) const {
	return false;
}

void FCollider::emit_actor_entered_signal([[maybe_unused]] FActor* actor, [[maybe_unused]] bool is_entered) {
}

void FCollider::emit_actor_collision_signal([[maybe_unused]] FActor* actor, [[maybe_unused]] bool is_started) {
}

}	 // namespace fragile::framework::physics
