#ifndef __FRAGILE_ROOM_PLACEHOLDER_H__
#define __FRAGILE_ROOM_PLACEHOLDER_H__

#include "fragile/framework/actor.h"
#include "fragile/interface/container.h"
#include "fragile/interface/interfaces.h"
#include "fragile/utils/register_helper.h"

namespace fragile::framework {
class FRoom;

class FRoomPlaceholder : public FActor, IMPLEMENTS(IContainer) {
	GDCLASS(FRoomPlaceholder, FActor);

private:
	String room_path{};
	Vector2 room_size{};
	bool data_broken{ false };

	void sync_room_data();
	void draw_centered_text(const String& text, const Vector2& center, const Color& color) const;

protected:
	static void _bind_methods();

public:
	FORWARD_PROPERTY_FROM(IContainer, Color, debug_color);

	void set_room_path(const String& path);
	[[nodiscard]] String get_room_path() const { return room_path; }

	void set_room_size(const Vector2& size);
	[[nodiscard]] Vector2 get_room_size() const { return room_size; }

	void _notification(int p_what);
	void _draw() override;

	[[nodiscard]] FRoom* get_room() const;

	void request_loading(const Callable& callback, bool is_critical);
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_ROOM_PLACEHOLDER_H__
