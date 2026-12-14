#include "fragile/framework/info.h"

#include "fragile/utils/register_helper.h"

namespace fragile::framework {

void FInfo::_bind_methods() {
	ADD_METHOD(FInfo, get_actor);
}

FActor* FInfo::get_actor() const {
	auto* parent = get_parent();
	if (auto* actor = cast_to<FActor>(parent); actor != nullptr) {
		return actor;
	}

	return nullptr;
}

}	 // namespace fragile::framework
