#ifndef __FRAGILE_FLIPBOOK_DATA_H__
#define __FRAGILE_FLIPBOOK_DATA_H__

#include "../../global.h"

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/variant/typed_dictionary.hpp>
#include <optional>

namespace fragile::framework::animation {

class FFrameData : public Resource {
	GDCLASS(FFrameData, Resource);

private:
	TypedDictionary<uint32_t, Variant> data;

protected:
	static void _bind_methods();

public:
	void set_data(const TypedDictionary<uint32_t, Variant>& data) { this->data = data; }
	[[nodiscard]] TypedDictionary<uint32_t, Variant> get_data() const { return data; }

	[[nodiscard]] Variant get_variant(uint32_t frame) const;
};

class FFrameEvent : public Resource {
	GDCLASS(FFrameEvent, Resource);

private:
	TypedDictionary<uint32_t, StringName> events;

protected:
	static void _bind_methods();

public:
	void set_events(const TypedDictionary<uint32_t, StringName>& events) { this->events = events; }
	[[nodiscard]] TypedDictionary<uint32_t, StringName> get_events() const { return events; }

	[[nodiscard]] StringName get_event(uint32_t frame) const;
};

class FFlipbookData : public Resource {
	GDCLASS(FFlipbookData, Resource);

public:
	template <typename T>
	using AnimationData = TypedDictionary<StringName, Ref<T>>;
	using CustomizedEvents = AnimationData<FFrameEvent>;
	using CustomizedData = AnimationData<FFrameData>;

private:
	CustomizedEvents customized_events{};
	CustomizedData customized_data{};

protected:
	static void _bind_methods();

public:
	void set_customized_events(const CustomizedEvents& events) { customized_events = events; }
	[[nodiscard]] CustomizedEvents get_customized_events() const { return customized_events; }

	void set_customized_data(const CustomizedData& data) { customized_data = data; }
	[[nodiscard]] CustomizedData get_customized_data() const { return customized_data; }

	[[nodiscard]] StringName get_event(const StringName& anim, uint32_t index) const;
	[[nodiscard]] Variant get_data(const StringName& anim, uint32_t index) const;
};

}	 // namespace fragile::framework::animation

#endif	// __FRAGILE_FLIPBOOK_DATA_H__
