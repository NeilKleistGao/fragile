#ifndef __FRAGILE_ASSET_LOADER_H__
#define __FRAGILE_ASSET_LOADER_H__

#include "fragile/global.h"
#include "fragile/interface/interfaces.h"
#include "fragile/interface/singleton.h"

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/templates/hash_map.hpp>

namespace fragile::framework {

class FAssetLoader : public Node, IMPLEMENTS(ISingleton<FAssetLoader>) {
	GDCLASS(FAssetLoader, Node);

private:
	struct Task {
		Node* sender{ nullptr };
		String path{};
		String type_hint{};
		bool is_critical{ false };
		bool submitted{ false };
		bool cancelled{ false };
		TypedArray<Callable> callback{};
	};

	HashMap<String, Task> tasks{};
	;
	uint32_t max_concurrent_background_tasks{ 3 };
	uint32_t concurrent_background_tasks{ 0 };

	void query();

protected:
	static void _bind_methods();

public:
	void attach_to_tree();

	void _notification(int p_what);

	static FAssetLoader* get_singleton();

	void load(Node* sender, const String& path, const String& type_hint, const Callable& callback, bool is_critical);
	void cancel(const String& path);
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_ASSET_LOADER_H__
