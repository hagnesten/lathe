#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "workshop/networking/networking.h"

#define GUESSING_LISTED "20"

namespace workshop {

	struct guess_row {

		const net::traced_tick* told = nullptr;
		int32_t player = 0;

	};

	void guessing_register ( action_registry& registry );

	bool guessing_list ( action_context& at, const action_values& given, action_result& out );

	bool guessing_pick ( action_context& at, const action_values& given, action_result& out );

	void guessing_rows ( const network_play& of, bool all, stock::list < guess_row >& out );

	int32_t guessing_picked ( const network_play& of, const stock::list < guess_row >& rows );

	void guessing_part ( const network_play& of, const guess_row& row, stock::writer& out );

	void guessing_field ( const network_play& of, const guess_row& row, const net::traced_field& one, stock::writer& out );

	void guessing_values ( const network_play& of, const guess_row& row, const net::traced_field& one, stock::writer& guessed, stock::writer& told, stock::writer& apart );

	void guessing_result ( const guess_row& row, stock::writer& out );

	void guessing_describe ( const network_play& of, const guess_row& row, stock::writer& out );

}