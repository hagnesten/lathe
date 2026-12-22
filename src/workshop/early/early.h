#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "workshop/networking/networking.h"

#define EARLY_LISTED "20"

namespace workshop {

	struct early_row {

		const net::guess_note* note = nullptr;
		int32_t player = 0;

	};

	void early_register ( action_registry& registry );

	bool early_list ( action_context& at, const action_values& given, action_result& out );

	void early_rows ( const network_play& of, stock::list < early_row >& out );

	const stock::text& early_event ( const network_play& of, const early_row& row );

	void early_result ( const early_row& row, stock::writer& out );

	void early_waited ( const network_play& of, const early_row& row, stock::writer& out );

}