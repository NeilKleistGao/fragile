#ifndef __FRAGILE_ASSET_LOADER_H__
#define __FRAGILE_ASSET_LOADER_H__

#include "fragile/global.h"
#include "fragile/interface/interfaces.h"
#include "fragile/interface/singleton.h"

#include <godot_cpp/classes/node.hpp>

namespace fragile::framework {

class FAssetLoader : public Node, IMPLEMENTS(ISingleton<FAssetLoader>) {
	GDCLASS(FAssetLoader, Node);

protected:
	static void _bind_methods();

public:
	void attach_to_tree();

	void _notification(int p_what);

	static FAssetLoader* get_singleton();
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_ASSET_LOADER_H__
