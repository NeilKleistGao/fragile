#ifndef __FRAGILE_INPUT_COMPONENT_H__
#define __FRAGILE_INPUT_COMPONENT_H__

#include "fragile/framework/enhanced_input.h"
#include "info.h"

#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/templates/list.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/string_name.hpp>

namespace fragile::framework {

/**
 * @brief Input listener component attached to a possessed pawn.
 *
 * Mirrors Unreal Engine's UInputComponent: a lightweight node that turns
 * FEnhancedInput actions into callables. It does not read input itself; it
 * registers with the FEnhancedInput singleton per bound action and is called
 * back by it when the action starts, is held, or completes.
 *
 * Lifetime belongs to the controller: FPlayerController creates one and
 * parents it to the pawn it possesses. The component unregisters itself from
 * FEnhancedInput when it is torn down, so it can be freed while actions are
 * still bound.
 */
class FInputComponent : public FInfo {
	GDCLASS(FInputComponent, FInfo)

private:
	/**
	 * @brief Handlers bound to actions, keyed by action name.
	 *
	 * One action can drive several handlers; they are called in the order they
	 * were bound. The keys are mirrored in FEnhancedInput's listener table; an
	 * entry is removed by unbind_action() once its last handler is gone, and
	 * by the NOTIFICATION_PREDELETE handler.
	 */
	HashMap<StringName, List<Callable>> bindings{};

	/**
	 * @brief Whether action updates currently reach the bound handlers.
	 *
	 * Toggled by enable_input()/disable_input(); updates arriving while
	 * disabled are dropped by receive_action_data().
	 */
	bool enabled{ true };

protected:
	static void _bind_methods();

public:
	void _notification(int p_what);

	/**
	 * @brief Delivers one action state update to every handler of @p action.
	 *
	 * Called by FEnhancedInput for every registered component; not meant to
	 * be called by user code. Updates for actions without a bound handler are
	 * ignored.
	 *
	 * @param action Action name.
	 * @param type Kind of update: INPUT_STARTED when the action was just
	 *        pressed, INPUT_ONGOING while it is being held this frame,
	 *        INPUT_COMPLETED when the action was just released.
	 * @param strength Action value in [0, 1]: 1.0 for digital (keyboard)
	 *        input, the deadzone-remapped axis value for analog (joystick)
	 *        input. Released actions report 0.
	 */
	void receive_action_data(const StringName& action, FEnhancedInput::InputEventType type, float strength);

	/**
	 * @brief Appends @p handler to the handlers of @p action and registers
	 * this component.
	 *
	 * An action can carry any number of handlers; they are called in the order
	 * they were bound. Binding the same @p handler to @p action twice is
	 * ignored, so the (action, handler) pair is the unit that unbind_action()
	 * removes. FEnhancedInput registers the component once per action, so an
	 * action that already has handlers is not registered again.
	 *
	 * The handler is only stored when @p action exists in the project's
	 * InputMap; an unknown action logs an error. When FEnhancedInput does not
	 * exist (for example outside a running project) the call is a no-op.
	 *
	 * @param action Action whose state updates should reach @p handler.
	 * @param handler Callable receiving (type, strength), where type is an
	 *        FEnhancedInput::InputEventType.
	 */
	void bind_action(const StringName& action, const Callable& handler);

	/**
	 * @brief Removes @p handler from the handlers of @p action.
	 *
	 * The action keeps every other handler and is only unregistered from
	 * FEnhancedInput's listener table once its last handler is gone. Removing
	 * a handler that is not bound is a no-op.
	 *
	 * @param action Action to unbind @p handler from.
	 * @param handler Handler to remove; must be the Callable passed to
	 *        bind_action().
	 */
	void unbind_action(const StringName& action, const Callable& handler);

	/** @brief Enables delivery of action updates to the bound handlers. */
	void enable_input() { enabled = true; }

	/**
	 * @brief Stops action updates from reaching the bound handlers.
	 *
	 * The bindings stay registered; only delivery is paused.
	 */
	void disable_input() { enabled = false; }

	/**
	 * @brief Checks whether action updates currently reach the handlers.
	 *
	 * @return @c true while input is enabled (the default).
	 */
	[[nodiscard]] bool is_input_enabled() const { return enabled; }
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_INPUT_COMPONENT_H__
