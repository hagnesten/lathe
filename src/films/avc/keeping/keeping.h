#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/avc/state/state.h"

namespace films {

	void avc_order_make ( avc_decoder& of, const avc_head& head, int32_t* out );

	int32_t avc_order_counted ( const avc_rules& rules, const avc_head& head, int32_t offset );

	int32_t avc_slot_take ( avc_decoder& of );

	void avc_planes_make ( avc_decoder& of, avc_picture& to );

	void avc_gaps_fill ( avc_decoder& of, const avc_head& head );

	int32_t avc_missing_make ( avc_decoder& of, int32_t number );

	int32_t avc_latest ( const avc_decoder& of );

	void avc_wrap ( avc_decoder& of, int32_t number );

	void avc_slide ( avc_decoder& of );

	int32_t avc_source_number ( const avc_decoder& of, const avc_source& one, bool far, int32_t parts );

	bool avc_source_find ( const avc_decoder& of, int32_t number, bool far, int32_t parts, avc_source& out );

	void avc_far_free ( avc_decoder& of, int32_t place, int32_t but );

	void avc_mark_apply ( avc_decoder& of, const avc_head& head, const avc_mark& mark );

	void avc_keep ( avc_decoder& of, const avc_head& head );

	void avc_forget ( avc_decoder& of );

}