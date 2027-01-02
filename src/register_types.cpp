#include "register_types.h"

#include "fragile/fragile.h"

#include <gdextension_interface.h>

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

using namespace godot;

namespace {
/**
 * @brief Creates one engine singleton and schedules its scene-tree attachment.
 *
 * Instantiates @p T with memnew, registers it under @p name with the Engine
 * and defers a call to its attach_to_tree() so the node joins the scene tree
 * once it exists (see the note below).
 *
 * @tparam T Singleton class to instantiate.
 * @param name Name to register the singleton under.
 */
template <typename T>
void register_singleton(const StringName& name) {
	auto* instance = memnew(T);
	Engine::get_singleton()->register_singleton(name, instance);
	// Engine singletons have no scene placement, but a Node needs to be inside
	// the tree to receive input callbacks. The SceneTree does not exist yet at
	// this initialization level, so join it from the first deferred message
	// (attach_to_tree() is idempotent and skips the editor).
	instance->call_deferred("attach_to_tree");
}

/**
 * @brief Removes one engine singleton registration and frees its instance.
 *
 * A no-op when the singleton is already gone - at runtime the scene tree has
 * freed the node and the ISingleton::predelete() hook has dropped the
 * registration. In the editor, where the node never joined the tree, this
 * frees the instance the engine does not own (otherwise ObjectDB reports a
 * leaked instance at exit).
 *
 * @tparam T Singleton class the registration points at.
 * @param name Name the singleton is registered under.
 */
template <typename T>
void unregister_singleton(const StringName& name) {
	if (Engine::get_singleton()->has_singleton(name)) {
		auto* instance = Object::cast_to<T>(Engine::get_singleton()->get_singleton(name));
		Engine::get_singleton()->unregister_singleton(name);
		// The engine does not own singletons: free it, otherwise ObjectDB
		// reports a leaked instance at exit. At runtime the scene tree has
		// already freed it and dropped the registration, so this is a no-op.
		if (instance != nullptr) {
			memdelete(instance);
		}
	}
}
}	 //namespace

void initialize_fragile_module(ModuleInitializationLevel p_level) {
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}

#if GODOT_VERSION_MAJOR != FRAGILE_EXPECTED_GODOT_MAJOR_VERSION || GODOT_VERSION_MINOR != FRAGILE_EXPECTED_GODOT_MINOR_VERSION
	WARN_PRINT_ONCE_ED("This Godot version may not be fully supported.")
#endif

	ClassDB::register_class<fragile::framework::FInfo>();
	ClassDB::register_class<fragile::framework::FComponent>();
	ClassDB::register_class<fragile::framework::FInputComponent>();
	ClassDB::register_class<fragile::framework::FGameMode>();
	ClassDB::register_class<fragile::framework::FActor>();
	ClassDB::register_class<fragile::framework::FLevel>();
	ClassDB::register_class<fragile::framework::FWorld>();
	ClassDB::register_class<fragile::framework::FPawn>();
	ClassDB::register_class<fragile::framework::FCharacter>();
	ClassDB::register_abstract_class<fragile::framework::FController>();
	ClassDB::register_class<fragile::framework::FPlayerController>();
	ClassDB::register_abstract_class<fragile::framework::FEnhancedInput>();
	ClassDB::register_class<fragile::framework::FSpawnPoint>();
	ClassDB::register_class<fragile::framework::FTileMap>();
	ClassDB::register_abstract_class<fragile::framework::physics::FCollider>();
	ClassDB::register_abstract_class<fragile::framework::physics::FShapeCollider>();
	ClassDB::register_class<fragile::framework::physics::FAABB>();
	ClassDB::register_class<fragile::framework::FAnimator>();
	ClassDB::register_class<fragile::framework::animation::FFlipbookNode>();
	ClassDB::register_class<fragile::framework::animation::FFlipbookState>();
	ClassDB::register_class<fragile::framework::animation::FFrameData>();
	ClassDB::register_class<fragile::framework::animation::FFrameEvent>();
	ClassDB::register_class<fragile::framework::animation::FFlipbookData>();
	ClassDB::register_abstract_class<fragile::framework::tile::FTerrainProfile>();
	ClassDB::register_abstract_class<fragile::framework::tile::FTerrain>();
	ClassDB::register_abstract_class<fragile::framework::physics::FHitResult>();
	ClassDB::register_class<fragile::framework::FPlayerState>();
	ClassDB::register_class<fragile::framework::FAIController>();
	ClassDB::register_abstract_class<fragile::framework::physics::FPhysicsWorld>();
	ClassDB::register_class<fragile::framework::physics::FTileCollider>();
	ClassDB::register_class<fragile::framework::physics::FCircle>();
	ClassDB::register_class<fragile::framework::FWidget>();
	ClassDB::register_class<fragile::framework::FRoom>();
	ClassDB::register_class<fragile::framework::FRoomPlaceholder>();
	ClassDB::register_abstract_class<fragile::framework::FAssetLoader>();
	ClassDB::register_class<fragile::framework::FCamera>();
	ClassDB::register_class<fragile::framework::FTeleporter>();

	ClassDB::register_class<fragile::top_down::FTopDownController>();
	ClassDB::register_class<fragile::top_down::FTopDownMovementComponent>();

	register_singleton<fragile::framework::FEnhancedInput>("EnhancedInput");
	register_singleton<fragile::framework::physics::FPhysicsWorld>("PhysicsWorld");
	register_singleton<fragile::framework::tile::FTerrainProfile>("TerrainProfile");
	register_singleton<fragile::framework::FAssetLoader>("AssetLoader");
	fragile::framework::tile::FTerrainProfile::register_editor_settings();
	fragile::top_down::FTopDownMovementComponent::register_project_settings();
}

void uninitialize_fragile_module(ModuleInitializationLevel p_level) {
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}

	if (const Engine* engine = Engine::get_singleton(); engine != nullptr) {
		unregister_singleton<fragile::framework::FEnhancedInput>("EnhancedInput");
		unregister_singleton<fragile::framework::physics::FPhysicsWorld>("PhysicsWorld");
		unregister_singleton<fragile::framework::tile::FTerrainProfile>("TerrainProfile");
		unregister_singleton<fragile::framework::FAssetLoader>("AssetLoader");
	}
}

extern "C" {

// Initialization.
GDExtensionBool GDE_EXPORT fragile_library_init(GDExtensionInterfaceGetProcAddress p_get_proc_address, GDExtensionClassLibraryPtr p_library, GDExtensionInitialization* r_initialization) {
	GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);

	init_obj.register_initializer(initialize_fragile_module);
	init_obj.register_terminator(uninitialize_fragile_module);
	init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);

	return init_obj.init();
}
}
