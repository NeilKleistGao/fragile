#include "fragile/interface/collidable.h"

#include "fragile/framework/actor.h"
#include "fragile/framework/physics/aabb.h"

#include <algorithm>
#include <godot_cpp/classes/node.hpp>

namespace fragile::interface {

bool ICollidable::can_be_collided() {
	const auto* self = dynamic_cast<framework::FActor*>(this);
	if (self == nullptr) {
		return false;
	}

	const auto children = self->get_children();
	return std::any_of(children.begin(), children.end(), [](const Variant& node) {
		return Object::cast_to<framework::physics::FAABB>(node) != nullptr;
	});
}

Ref<framework::physics::FHitResult> ICollidable::hit_point(const Vector2& point, uint32_t mask) {
	return {};
}

Ref<framework::physics::FHitResult> ICollidable::hit_segment(const Vector2& from, const Vector2& to, uint32_t mask) {
	return {};
}

}	 // namespace fragile::interface
