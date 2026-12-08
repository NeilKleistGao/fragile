#include "fragile/framework/physics/hit_result.h"

#include "fragile/framework/actor.h"
#include "fragile/utils/register_helper.h"

namespace fragile::framework::physics {

void FHitResult::_bind_methods() {
	ADD_METHOD(FHitResult, get_hit_actor);
	ADD_METHOD(FHitResult, get_hit_point);
}

}	 // namespace fragile::framework::physics
