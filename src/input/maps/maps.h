#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"
#include "input/actions/actions.h"

#define MAPS_VERSION 1
#define MAPS_NO_KEY "None"
#define MAPS_NO_BUTTON "none"

namespace input {

	struct map_reader {

		const stock::lines_document* document = nullptr;
		action_map* into = nullptr;
		int32_t line = 0;
		int32_t token = 0;
		stock::text problem;

	};

	bool maps_read ( const char* letters, int32_t size, action_map& out, stock::text& why );

	bool maps_read_action ( map_reader& reader );

	bool maps_read_binding ( map_reader& reader );

	bool maps_turns ( bind_source source );

	bool maps_read_option ( map_reader& reader, const char* word, binding& bound );

	bool maps_fail ( map_reader& reader, const char* what );

	const stock::lines_token* maps_next ( map_reader& reader );

	bool maps_word ( map_reader& reader, stock::text& out );

	bool maps_number ( map_reader& reader, double& out );

	bool maps_whole ( map_reader& reader, int32_t& out );

	bool maps_key ( map_reader& reader, int32_t& out );

	bool maps_pad_button ( map_reader& reader, int32_t& out );

	bool maps_pad_axis ( map_reader& reader, int32_t& out );

	void maps_write ( const action_map& map, stock::lines_writer& out );

	void maps_write_binding ( const action& one, const binding& bound, stock::lines_writer& out );

	const char* maps_kind_name ( action_kind kind );

}