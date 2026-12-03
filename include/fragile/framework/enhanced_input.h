#ifndef __FRAGILE_ENHANCED_INPUT_H__
#define __FRAGILE_ENHANCED_INPUT_H__

#include "fragile/interface/interfaces.h"
#include "fragile/interface/singleton.h"
#include "info.h"

#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/input_map.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/templates/hash_set.hpp>
#include <godot_cpp/templates/list.hpp>

namespace fragile::framework {

class FInputComponent;

/**
 * @brief Process-wide dispatcher that turns InputMap actions into callbacks.
 *
 * Registered as the "EnhancedInput" engine singleton when the module loads,
 * so it exists for the whole process and never has to be placed in a scene.
 * At runtime the module then parents it under the scene tree root (deferred,
 * because the tree does not exist yet during module initialization), which is
 * what lets it receive _unhandled_input() and _physics_process() callbacks.
 *
 * It listens to unhandled input events, remembers which actions are held, and
 * broadcasts InputEventType updates (started/ongoing/completed) to the
 * FInputComponent listeners registered per action. It also maps input events
 * back to the project's actions for rebinding and "is this event already
 * used?" checks.
 *
 * FEnhancedInput is registered as abstract: the only instance is the
 * singleton created by initialize_fragile_module().
 */
class FEnhancedInput : public FInfo, IMPLEMENTS(ISingleton<FEnhancedInput>) {
	GDCLASS(FEnhancedInput, FInfo)

public:
	/**
	 * @brief Kind of one action state update delivered to the handlers.
	 *
	 * Exactly one kind is delivered per update: INPUT_STARTED when the
	 * action was just pressed, INPUT_ONGOING every physics frame while it
	 * is held, INPUT_COMPLETED when the action was just released.
	 */
	enum InputEventType {
		INPUT_STARTED,
		INPUT_ONGOING,
		INPUT_COMPLETED
	};

private:
	// Engine InputMap resolved at ready.
	InputMap* input_map{ nullptr };

	/**
	 * @brief Listeners to notify per action, keyed by action name.
	 *
	 * Populated by FInputComponent::bind_action(); an action's entry is
	 * removed by unbind_action() once the component has no handler left for
	 * it, and when a component is torn down.
	 */
	HashMap<StringName, List<FInputComponent*>> listeners{};

	/**
	 * @brief Actions currently held, refreshed every physics frame.
	 *
	 * A held action produces no new input event, so it is re-broadcast as
	 * INPUT_ONGOING from here once per physics frame.
	 */
	HashSet<StringName> activated_actions{};

	/**
	 * @brief Sends one state update for @p action to every listener.
	 *
	 * @param action Action name to broadcast.
	 * @param type Kind of update: INPUT_STARTED when the action was just
	 *        pressed, INPUT_ONGOING while it is being held this frame,
	 *        INPUT_COMPLETED when the action was just released.
	 * @param strength Action value in [0, 1]: 1.0 for digital (keyboard)
	 *        input, the deadzone-remapped axis value for analog (joystick)
	 *        input. Released actions broadcast 0.
	 */
	void broadcast_action(const StringName& action, InputEventType type, float strength);

	/**
	 * @brief Returns the InputMap to use, resolving it lazily when needed.
	 *
	 * The cached pointer is only set once ready; editor tooling can call
	 * rebind()/is_bound() before that, so fall back to the engine singleton.
	 *
	 * @return The InputMap, or @c nullptr when the engine is not ready.
	 */
	[[nodiscard]] InputMap* get_input_map() const;

protected:
	static void _bind_methods();

public:
	/**
	 * @brief Parents the singleton under the scene tree root.
	 *
	 * Called deferred by initialize_fragile_module(): the SceneTree is created
	 * after MODULE_INITIALIZATION_LEVEL_SCENE, so it cannot be joined during
	 * module initialization. Runtime only - in the editor the dispatcher has
	 * nothing to do and would just consume editor input. Idempotent, so calling
	 * it again once attached is harmless.
	 */
	void attach_to_tree();

	void _notification(int p_what);

	void _physics_process(double p_delta) override;

	void _unhandled_input(const Ref<InputEvent>& p_event) override;

	/**
	 * @brief Rebinds @p action to @p event.
	 *
	 * Does nothing when @p action already matches @p event; otherwise the
	 * action's previous events are replaced by @p event.
	 *
	 * @param action Action to rebind.
	 * @param event Input event that should trigger the action.
	 */
	void rebind(const StringName& action, const Ref<InputEvent>& event) const;

	/**
	 * @brief Checks whether @p event already triggers a project action.
	 *
	 * Built-in "ui_*" actions are ignored so UI navigation does not count as
	 * a gameplay binding.
	 *
	 * @param event Input event to look up.
	 * @return @c true when any project action matches @p event.
	 */
	[[nodiscard]] bool is_bound(const Ref<InputEvent>& event) const;

	/**
	 * @brief Registers @p input_component as a listener of @p action.
	 *
	 * Registering the same component for the same action twice is ignored.
	 *
	 * @param action Action to listen to.
	 * @param input_component Component to notify on updates; never owned here.
	 */
	void register_listener(const StringName& action, FInputComponent* input_component);

	/**
	 * @brief Removes @p input_component from the listeners of @p action.
	 *
	 * A no-op when the component is not registered for that action.
	 *
	 * @param action Action to stop listening to.
	 * @param input_component Component to remove; only its instance ID is used.
	 */
	void unregister_listener(const StringName& action, const FInputComponent* input_component);

	/**
	 * @brief Returns the "EnhancedInput" singleton.
	 *
	 * @return The singleton, or @c nullptr when the module is not initialized
	 *         or the singleton has already been torn down.
	 */
	static FEnhancedInput* get_singleton();

	/**
	 * @brief Checks whether @p action exists in the project's InputMap.
	 *
	 * Unlike is_bound() this also accepts the built-in "ui_*" actions. Used
	 * by FInputComponent::bind_action() to refuse unknown actions.
	 *
	 * @param action Action name to look up.
	 * @return @c true when the InputMap defines @p action.
	 */
	bool is_valid_action(const StringName& action) const;
};

}	 // namespace fragile::framework

VARIANT_ENUM_CAST(fragile::framework::FEnhancedInput::InputEventType);

#endif	// __FRAGILE_ENHANCED_INPUT_H__
