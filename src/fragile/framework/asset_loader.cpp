#include "fragile/framework/asset_loader.h"

#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/resource_uid.hpp>

namespace fragile::framework {

void FAssetLoader::_bind_methods() {
	ADD_METHOD(FAssetLoader, attach_to_tree);
}

void FAssetLoader::attach_to_tree() {
	ATTACH_TO_TREE("AssetLoader");
}

void FAssetLoader::query() {
	auto* loader = ResourceLoader::get_singleton();
	TypedArray<String> to_be_cleaned{};
	const auto clean = [&to_be_cleaned, this](const String& key, bool is_critical) {
		to_be_cleaned.push_back(key);
		if (!is_critical) {
			--concurrent_background_tasks;
		}
	};

	for (auto& kv : tasks) {
		if (auto& [sender, path, type_hint, is_critical, submitted, cancelled, callback] = kv.value; submitted) {
			Array progress;
			switch (const auto status = loader->load_threaded_get_status(kv.key, progress)) {
				case ResourceLoader::THREAD_LOAD_LOADED: {
					auto res = loader->load_threaded_get(kv.key);
					if (!cancelled) {
						for (const auto& ele : callback) {
							Callable f = ele;
							auto _ = f.call(sender, kv.key, res);
						}
					}

					clean(kv.key, is_critical);
				} break;
				case ResourceLoader::THREAD_LOAD_FAILED: {
					print_error(String{ "cannot load resource " } + kv.key);
					clean(kv.key, is_critical);
				} break;
				case ResourceLoader::THREAD_LOAD_INVALID_RESOURCE: {
					clean(kv.key, is_critical);
				} break;
				default: {
				}
			}
		}
		else {
			if (is_critical || concurrent_background_tasks < max_concurrent_background_tasks) {
				if (const auto err = loader->load_threaded_request(path, type_hint); err != OK) {
					print_error(String{ "cannot load resource " } + path);
					to_be_cleaned.push_back(path);
					continue;
				}

				submitted = true;
				if (!is_critical) {
					++concurrent_background_tasks;
				}
			}
		}
	}

	for (const auto& e : to_be_cleaned) {
		tasks.erase(e);
	}
}

void FAssetLoader::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_READY: {
			FRAGILE_RUNTIME_API;
			set_process(true);
		} break;
		case NOTIFICATION_PREDELETE: {
			predelete("AssetLoader");
		} break;
		case NOTIFICATION_PROCESS: {
			FRAGILE_RUNTIME_API;
			query();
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

void FAssetLoader::load(Node* sender, const String& path, const String& type_hint, const Callable& callback, bool is_critical) {
	const auto key = ResourceUID::ensure_path(path);
	if (!tasks.has(path)) {
		const Task task{
			sender,
			key,
			type_hint,
			is_critical,
			false,
			false,
			TypedArray<Callable>{ callback }
		};

		tasks.insert(key, task);
	}
	else {
		auto& task = tasks[key];
		task.sender = sender;
		task.type_hint = type_hint;
		task.is_critical = is_critical;
		task.cancelled = false;
		task.callback.push_back(callback);
	}
}

void FAssetLoader::cancel(const String& path) {
	const auto it = tasks.find(path);
	if (it == tasks.end()) {
		return;
	}

	if (auto& task = it->value; task.submitted) {
		task.cancelled = true;
	}
	else {
		tasks.remove(it);
	}
}

}	 // namespace fragile::framework
