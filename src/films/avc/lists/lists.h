#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/avc/state/state.h"

#define AVC_ENTRIES_MOST ( AVC_PICTURES * 2 + AVC_LIST_MOST + 2 )

namespace films {

	enum class avc_sorting : uint8_t {

		BY_NUMBER,
		BY_PLACE,
		BEFORE,
		AFTER

	};

	struct avc_entries {

		avc_source all [ AVC_ENTRIES_MOST ];
		int32_t count = 0;

	};

	void avc_lists_make ( avc_decoder& of, avc_slice& to );

	void avc_list_start ( const avc_decoder& of, const avc_head& head, avc_sorting by, avc_entries& out );

	void avc_list_gather ( const avc_decoder& of, const avc_head& head, avc_sorting by, avc_entries& out );

	bool avc_list_ahead ( const avc_decoder& of, avc_sorting by, int32_t now, int32_t a, int32_t b );

	void avc_list_halves ( const avc_decoder& of, const avc_entries& from, bool far, int32_t parts, avc_entries& out );

	void avc_list_order ( const avc_decoder& of, const avc_head& head, int32_t list, avc_source* entries );

	void avc_list_mend ( avc_decoder& of, int32_t parts, int32_t count, avc_source* entries );

}