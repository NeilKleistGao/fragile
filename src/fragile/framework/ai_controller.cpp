#include "fragile/framework/ai_controller.h"

#include "fragile/utils/editor.h"
#include "fragile/utils/register_helper.h"
#include "fragile/utils/type_check.h"

namespace fragile::framework {

void FAIController::_bind_methods() {
}

void FAIController::_notification(int p_what) {
	FController::_notification(p_what);

	switch (p_what) {
		case NOTIFICATION_READY: {
			if (get_parent() != nullptr) {
				navi_agent = utils::init_with<NavigationAgent2D>(get_parent(), "NaviAgent");
			}

			FRAGILE_RUNTIME_API;
			if (navi_agent == nullptr) {
				navi_agent = utils::get_first_child_of<NavigationAgent2D>(get_parent());
			}
		} break;
		case NOTIFICATION_PREDELETE: {
			navi_agent = nullptr;
		} break;
	}
}

}	 // namespace fragile::framework
