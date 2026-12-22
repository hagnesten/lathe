#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "workshop/networking/networking.h"

#define SHOOTING_LISTED "20"

namespace workshop {

	struct shot_row {

		const net::shot* seen = nullptr;
		const net::shot* ruled = nullptr;
		net::shot_verdict verdict;

	};

	void shooting_register ( action_registry& registry );

	bool shooting_list ( action_context& at, const action_values& given, action_result& out );

	bool shooting_pick ( action_context& at, const action_values& given, action_result& out );

	void shooting_rows ( const network_play& of, stock::list < shot_row >& out );

	int32_t shooting_picked ( const network_play& of, const stock::list < shot_row >& rows );

	const net::shot& shooting_shot ( const shot_row& row );

	bool shooting_same ( const net::shot& a, const net::shot& b );

	void shooting_when ( const shot_row& row, stock::writer& out );

	void shooting_saw ( const network_play& of, const shot_row& row, stock::writer& out );

	void shooting_hit ( const network_play& of, const net::shot* one, stock::writer& out );

	void shooting_rewound ( const network_play& of, const shot_row& row, stock::writer& out );

	void shooting_result ( const network_play& of, const shot_row& row, stock::writer& out );

	void shooting_describe ( const network_play& of, const shot_row& row, stock::writer& out );

}