#include "fragile/framework/animation/flipbook_data.h"

#include "fragile/utils/register_helper.h"

namespace fragile::framework::animation {

void FFrameData::_bind_methods() {
	ADD_DICTIONARY_PROPERTY(FFrameData, data, "data", "int;Variant");
}

Variant FFrameData::get_variant(uint32_t frame) const {
	return data.get(frame, {});
}

void FFrameEvent::_bind_methods() {
	ADD_DICTIONARY_PROPERTY(FFrameEvent, events, "events", "int;StringName");
}

StringName FFrameEvent::get_event(uint32_t frame) const {
	return events.get(frame, "");
}

void FFlipbookData::_bind_methods() {
	ADD_DICTIONARY_PROPERTY(FFlipbookData, customized_data, "data", "StringName;FFrameData");
	ADD_DICTIONARY_PROPERTY(FFlipbookData, customized_events, "events", "StringName;FFrameEvent");
}

StringName FFlipbookData::get_event(const StringName& anim, uint32_t index) const {
	if (customized_events.has(anim)) {
		if (const Ref<FFrameEvent>& res = customized_events[anim]; !res.is_null() && res.is_valid()) {
			return res->get_event(index);
		}
	}
	return "";
}

Variant FFlipbookData::get_data(const StringName& anim, uint32_t index) const {
	if (customized_data.has(anim)) {
		if (const Ref<FFrameData>& res = customized_data[anim]; !res.is_null() && res.is_valid()) {
			return res->get_variant(index);
		}
	}
	return {};
}

}	 // namespace fragile::framework::animation
