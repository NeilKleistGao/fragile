#include "fragile/framework/input_component.h"

#include "fragile/framework/enhanced_input.h"
#include "fragile/utils/register_helper.h"

namespace fragile::framework {

void FInputComponent::_bind_methods() {
	ADD_METHOD(FInputComponent, bind_action, "action", "handler");
	ADD_METHOD(FInputComponent, unbind_action, "action", "handler");
	ADD_METHOD(FInputComponent, enable_input);
	ADD_METHOD(FInputComponent, disable_input);
	ADD_METHOD(FInputComponent, is_input_enabled);
}

void FInputComponent::_notification(int p_what) {
	if (p_what != NOTIFICATION_PREDELETE) {
		return;
	}

	// The singleton normally outlives scene nodes, but it is unregistered
	// before the final module teardown, so do not assume it is still there.
	FEnhancedInput* enhanced_input = FEnhancedInput::get_singleton();
	if (enhanced_input == nullptr) {
		return;
	}

	for (const KeyValue<StringName, List<Callable>>& binding : bindings) {
		enhanced_input->unregister_listener(binding.key, this);
	}
	bindings.clear();
}

void FInputComponent::receive_action_data(const StringName& action, bool started, bool ongoing, bool completed, float strength) {
	const auto binding = bindings.find(action);
	if (!enabled || binding == bindings.end()) {
		return;
	}

	const List handlers(binding->value);
	for (const Callable& handler : handlers) {
		// the handlers have no return value
		auto _ = handler.call(started, ongoing, completed, strength);
	}
}

void FInputComponent::bind_action(const StringName& action, const Callable& handler) {
	FEnhancedInput* enhanced_input = FEnhancedInput::get_singleton();
	if (enhanced_input == nullptr) {
		return;
	}

	if (!enhanced_input->is_valid_action(action)) {
		print_error(action + StringName{ " is not a valid action." });
		return;
	}

	List<Callable>& handlers = bindings[action];
	if (handlers.find(handler) != nullptr) {
		return;
	}

	handlers.push_back(handler);
	enhanced_input->register_listener(action, this);
}

void FInputComponent::unbind_action(const StringName& action, const Callable& handler) {
	const auto binding = bindings.find(action);
	if (binding == bindings.end()) {
		return;
	}

	binding->value.erase(handler);
	if (!binding->value.is_empty()) {
		return;
	}

	bindings.erase(action);

	if (FEnhancedInput* enhanced_input = FEnhancedInput::get_singleton(); enhanced_input != nullptr) {
		enhanced_input->unregister_listener(action, this);
	}
}

}	 // namespace fragile::framework
