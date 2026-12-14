#include "fragile/framework/component.h"

#include "fragile/framework/actor.h"
#include "fragile/utils/register_helper.h"

namespace fragile::framework {

void FComponent::_bind_methods() {
	ADD_METHOD(FComponent, get_actor);
}

FActor* FComponent::get_actor() const {
	auto* parent = get_parent();
	if (auto* actor = cast_to<FActor>(parent); actor != nullptr) {
		return actor;
	}

	return nullptr;
}

}	 // namespace fragile::framework
