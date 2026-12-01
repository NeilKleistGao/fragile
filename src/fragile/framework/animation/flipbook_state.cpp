#include "fragile/framework/animation/flipbook_state.h"

#include "fragile/utils/register_helper.h"

namespace fragile::framework::animation {

void FFlipbookState::_bind_methods() {
	ADD_NAME_PROPERTY(FFlipbookState, animation_name, "name");
}

FFlipbookState::FFlipbookState() {
	restore_graph();
}

bool FFlipbookState::_set(const StringName& p_name, const Variant& p_value) {
	if (p_name == StringName{ "nodes/" } + node_name + StringName{ "/node" }) {
		if (!has_node(node_name)) {
			const Ref<FFlipbookNode> stored = p_value;
			if (stored.is_valid()) {
				flipbook_node = stored;
				flipbook_node->set_animation_name(animation_name);
			}

			restore_graph();
		}

		return true;
	}

	if (p_name == StringName{ "node_connections" }) {
		// The fixed output link already exists by the time this is replayed, so letting
		// AnimationNodeBlendTree apply the stored array would fail with a
		// duplicate-connection error. Apply the stored links here instead.
		restore_graph();

		const Array connections = p_value;
		if (connections.size() % 3 != 0) {
			return false;
		}

		for (int i = 0; i + 2 < connections.size(); i += 3) {
			const StringName input = connections[i];
			const int index = connections[i + 1];
			const StringName output = connections[i + 2];
			if (input == StringName{ "output" } && index == 0 && output == node_name) {
				continue;
			}

			connect_node(input, index, output);
		}

		return true;
	}

	return false;
}

bool FFlipbookState::_get(const StringName& p_name, Variant& r_ret) const {
	if (p_name == StringName{ "nodes/" } + node_name + StringName{ "/node" }) {
		r_ret = Variant();
		return true;
	}

	return false;
}

void FFlipbookState::set_animation_name(const StringName& name) {
	animation_name = name;
	if (flipbook_node.is_valid()) {
		flipbook_node->set_animation_name(animation_name);
	}
}

void FFlipbookState::restore_graph() {
	if (has_node(node_name)) {
		return;
	}

	if (flipbook_node.is_null()) {
		flipbook_node.instantiate();
		flipbook_node->set_animation_name(animation_name);
	}

	add_node(node_name, flipbook_node);
	connect_node(StringName{ "output" }, 0, node_name);
}

}	 // namespace fragile::framework::animation
