#include "fragile/framework/asset_loader.h"

#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"

namespace fragile::framework {

void FAssetLoader::_bind_methods() {
	ADD_METHOD(FAssetLoader, attach_to_tree);
}

void FAssetLoader::attach_to_tree() {
	ATTACH_TO_TREE("AssetLoader");
}

void FAssetLoader::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_PREDELETE: {
			predelete("AssetLoader");
		} break;
	}
}

FAssetLoader* FAssetLoader::get_singleton() {
	const Engine* engine = Engine::get_singleton();
	if (engine == nullptr || !engine->has_singleton("AssetLoader")) {
		return nullptr;
	}

	return cast_to<FAssetLoader>(engine->get_singleton("AssetLoader"));
}

}	 // namespace fragile::framework
