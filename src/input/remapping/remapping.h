#pragma once

#include "input/actions/actions.h"
#include "input/maps/maps.h"

#define REMAPPING_MOVED 4.0f
#define REMAPPING_PUSHED 0.5f
#define REMAPPING_NEVER -1ll

namespace input {

	struct remap_slot {

		int32_t action = ACTIONS_NONE;
		int32_t bound = ACTIONS_NONE;
		int32_t part = 0;
		bool pad = false;

	};

	struct remap_row {

		int32_t action = ACTIONS_NONE;
		const char* side = "";
		remap_slot keys;
		remap_slot pads;

	};

	enum class remap_device : int32_t {

		KEYS,
		PAD,
		TOUCH

	};

	struct remap_desk {

		action_map* map = nullptr;
		action_map shipped;
		remap_slot waiting;
		remap_slot taken;
		binding caught;
		os::pad_family family = os::pad_family::GENERIC;
		remap_device used = remap_device::KEYS;
		int64_t since = 0;
		int64_t kept = REMAPPING_NEVER;
		bool heard = false;
		bool holding = false;
		bool changed = false;

	};

	void remapping_start ( remap_desk& desk, action_map& map );

	void remapping_wait ( remap_desk& desk, const remap_slot& slot );

	void remapping_cancel ( remap_desk& desk );

	bool remapping_waits ( const remap_desk& desk );

	bool remapping_asks ( const remap_desk& desk );

	bool remapping_busy ( const remap_desk& desk );

	bool remapping_keeps ( const remap_desk& desk, const device_frame& now );

	void remapping_used ( remap_desk& desk, const device_change& one, const device_frame& now );

	void remapping_listen ( remap_desk& desk, const device_frame& now );

	void remapping_offer ( remap_desk& desk, const binding& pressed );

	void remapping_swap ( remap_desk& desk );

	void remapping_clear ( remap_desk& desk, const remap_slot& slot );

	void remapping_reset ( remap_desk& desk, int32_t action );

	void remapping_way ( remap_desk& desk, int32_t action );

	bool remapping_pressed ( const device_change& one, binding& out );

	bool remapping_fits ( const action_map& map, const remap_slot& slot, const binding& pressed );

	void remapping_put ( action_map& map, const remap_slot& slot, const binding& pressed );

	bool remapping_at ( const action_map& map, const remap_slot& slot, binding& out );

	bool remapping_same ( const binding& a, const binding& b );

	remap_slot remapping_holder ( const action_map& map, const remap_slot& wanted, const binding& pressed );

	void remapping_rows ( const action_map& map, int32_t action, stock::list < remap_row >& out );

	void remapping_slots ( const action& one, int32_t action, bool pad, stock::list < remap_slot >& out );

	int32_t remapping_parts ( const binding& bound );

	bool remapping_on_pad ( const binding& bound );

	stock::text remapping_words ( const binding& bound, os::pad_family family );

	stock::text remapping_button_words ( os::pad_button which, os::pad_family family );

	stock::text remapping_plain ( const char* name );

	void remapping_changes ( const remap_desk& desk, stock::lines_writer& out );

	bool remapping_read ( remap_desk& desk, const char* letters, int32_t size, stock::text& why );

	bool remapping_alike ( const action& a, const action& b );

}