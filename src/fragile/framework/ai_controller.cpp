#include "fragile/framework/ai_controller.h"

#include "fragile/utils/editor.h"

namespace fragile::framework {

void FAIController::_bind_methods() {
}

void FAIController::_notification(int p_what) {
	FController::_notification(p_what);

	switch (p_what) {
		case NOTIFICATION_READY: {
			FRAGILE_RUNTIME_API;

			navi_agent = utils::init_with<NavigationAgent2D>(get_parent(), "Navi");
		} break;
		case NOTIFICATION_PREDELETE: {
			navi_agent = nullptr;
		} break;
	}
}

}	 // namespace fragile::framework
