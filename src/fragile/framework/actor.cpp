#include "fragile/framework/actor.h"

#include "../../../include/fragile/framework/physics/aabb.h"
#include "fragile/framework/pawn.h"
#include "fragile/utils/register_helper.h"

namespace fragile::framework {

void FActor::_bind_methods() {
	ADD_PHYSICS2D_PROPERTY(FActor, collision_layer, "layer");
	ADD_PHYSICS2D_PROPERTY(FActor, collision_mask, "mask");
}

Ref<physics::FHitResult> FActor::hit_point(const Vector2& point, uint32_t mask) {
	Ref<physics::FHitResult> res;
	if (mask & collision_layer) {
		if (const auto* aabb = get_aabb(); aabb != nullptr && aabb->contains(point)) {
			res.instantiate();
			res->set_hit_actor(this);
			res->set_hit_point(point);
		}
	}
	return res;
}

Ref<physics::FHitResult> FActor::hit_segment(const Vector2& from, const Vector2& to, uint32_t mask) {
	Ref<physics::FHitResult> res;
	if (mask & collision_layer) {
		if (const auto* aabb = get_aabb(); aabb != nullptr) {
			Vector2 point;	// TODO: set normal?
			if (aabb->intersects_segment(from, to, &point)) {
				res.instantiate();
				res->set_hit_actor(this);
				res->set_hit_point(point);
			}
		}
	}
	return res;
}

physics::FAABB* FActor::get_aabb() const {
	physics::FAABB* aabb = nullptr;
	for (const auto& node : get_children()) {
		if (aabb = cast_to<physics::FAABB>(node); aabb != nullptr) {
			return aabb;
		}
	}
	return aabb;
}

}	 // namespace fragile::framework
