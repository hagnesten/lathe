#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/guests/casting/casting.h"
#include "content/guests/turning/turning.h"

#define STAMPING_KIND 212
#define STAMPING_WHOLE 21300000
#define STAMPING_CUSTOM 9
#define STAMPING_CORNERS 64
#define STAMPING_LAYER 65536

namespace content {

	const guest_plate& stamping_plate ( guest_company& company, int32_t file );

	void stamping_marks ( const sheet& from, guest_plate& out );

	void stamping_cut ( const sheet& from, int32_t node, guest_stamp& out );

	void stamping_pivot ( const sheet& from, int32_t node, const char* pivot, guest_stamp& out );

	void stamping_border ( const sheet& from, int32_t node, guest_stamp& out );

	void stamping_shape ( const sheet& from, int32_t node, guest_stamp& out );

	bool stamping_fits ( const guest_plate& plate, const guest_stamp* stamp );

	const guest_stamp* stamping_find ( const guest_plate& in, int64_t id );

	stock::text stamping_part ( const guest_plate& plate, const guest_stamp& stamp );

	void stamping_put ( guest_turn& turn, const guest_part& part, uint64_t key );

	void stamping_order ( guest_turn& turn, const guest_stand& stand, uint64_t key );

}