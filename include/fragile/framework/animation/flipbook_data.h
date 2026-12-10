#ifndef __FRAGILE_FLIPBOOK_DATA_H__
#define __FRAGILE_FLIPBOOK_DATA_H__

#include "../../global.h"

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/variant/typed_dictionary.hpp>
#include <optional>

namespace fragile::framework::animation {

/**
 * @brief Per-frame custom data of one flipbook animation.
 *
 * Stores one Variant per frame index as a frame -> value dictionary, e.g.
 * a footstep sound or damage amount per frame. FFlipbookData holds one of
 * these per animation and FAnimator reads it through
 * FFlipbookData::get_data() whenever the linked sprite advances a frame.
 */
class FFrameData : public Resource {
	GDCLASS(FFrameData, Resource);

private:
	/** @brief Frame index -> value entries of this animation. */
	TypedDictionary<uint32_t, Variant> data;

protected:
	static void _bind_methods();

public:
	/** @brief Sets the frame index -> value entries of this animation. */
	void set_data(const TypedDictionary<uint32_t, Variant>& data) { this->data = data; }
	/** @brief Returns the frame index -> value entries of this animation. */
	[[nodiscard]] TypedDictionary<uint32_t, Variant> get_data() const { return data; }

	/**
	 * @brief Returns the value stored for one frame.
	 *
	 * @param frame Frame index to look up.
	 * @return The stored Variant, or an empty Variant when the frame has no
	 *         entry.
	 */
	[[nodiscard]] Variant get_variant(uint32_t frame) const;
};

/**
 * @brief Per-frame events of one flipbook animation.
 *
 * Stores one event name per frame index as a frame -> StringName
 * dictionary, e.g. "hit" or "footstep". FFlipbookData holds one of these
 * per animation and FAnimator reports the current frame's event through
 * its @c on_frame_event signal (see FFlipbookData::get_event()).
 */
class FFrameEvent : public Resource {
	GDCLASS(FFrameEvent, Resource);

private:
	/** @brief Frame index -> event-name entries of this animation. */
	TypedDictionary<uint32_t, StringName> events;

protected:
	static void _bind_methods();

public:
	/** @brief Sets the frame index -> event-name entries of this animation. */
	void set_events(const TypedDictionary<uint32_t, StringName>& events) { this->events = events; }
	/** @brief Returns the frame index -> event-name entries of this animation. */
	[[nodiscard]] TypedDictionary<uint32_t, StringName> get_events() const { return events; }

	/**
	 * @brief Returns the event name stored for one frame.
	 *
	 * @param frame Frame index to look up.
	 * @return The stored event name, or an empty StringName when the frame
	 *         has no entry.
	 */
	[[nodiscard]] StringName get_event(uint32_t frame) const;
};

/**
 * @brief Flipbook metadata: per-frame events and data of named animations.
 *
 * Assigned to FAnimator through its @c flipbook_data property. For every
 * animation name it can hold an FFrameEvent resource (frame -> event name)
 * and an FFrameData resource (frame -> custom data); the animator looks
 * both up with get_event()/get_data() whenever the linked sprite advances
 * a frame and reports the result through its @c on_frame_event signal.
 * Animations without an entry simply produce no events.
 */
class FFlipbookData : public Resource {
	GDCLASS(FFlipbookData, Resource);

public:
	/** @brief Animation name -> resource mapping behind the customized_* dictionaries. */
	template <typename T>
	using AnimationData = TypedDictionary<StringName, Ref<T>>;
	/** @brief Animation name -> FFrameEvent mapping of per-frame events. */
	using CustomizedEvents = AnimationData<FFrameEvent>;
	/** @brief Animation name -> FFrameData mapping of per-frame data. */
	using CustomizedData = AnimationData<FFrameData>;

private:
	CustomizedEvents customized_events{};
	CustomizedData customized_data{};

protected:
	static void _bind_methods();

public:
	/** @brief Sets the animation name -> FFrameEvent mapping. */
	void set_customized_events(const CustomizedEvents& events) { customized_events = events; }
	/** @brief Returns the animation name -> FFrameEvent mapping. */
	[[nodiscard]] CustomizedEvents get_customized_events() const { return customized_events; }

	/** @brief Sets the animation name -> FFrameData mapping. */
	void set_customized_data(const CustomizedData& data) { customized_data = data; }
	/** @brief Returns the animation name -> FFrameData mapping. */
	[[nodiscard]] CustomizedData get_customized_data() const { return customized_data; }

	/**
	 * @brief Returns the event of one animation's frame.
	 *
	 * @param anim Animation name to look up.
	 * @param index Frame index inside the animation.
	 * @return The frame's event name, or an empty StringName when the
	 *         animation or frame has no entry.
	 */
	[[nodiscard]] StringName get_event(const StringName& anim, uint32_t index) const;

	/**
	 * @brief Returns the custom data of one animation's frame.
	 *
	 * @param anim Animation name to look up.
	 * @param index Frame index inside the animation.
	 * @return The frame's data, or an empty Variant when the animation or
	 *         frame has no entry.
	 */
	[[nodiscard]] Variant get_data(const StringName& anim, uint32_t index) const;
};

}	 // namespace fragile::framework::animation

#endif	// __FRAGILE_FLIPBOOK_DATA_H__
