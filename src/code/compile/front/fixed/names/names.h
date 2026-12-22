#pragma once

#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/mangle/mangle.h"

namespace code {

	struct fixed_step {

		bool element = false;
		int64_t index = 0;
		int32_t name = -1;

	};

	int32_t fixed_names_variable ( const translation& t, int32_t symbol );

	int32_t fixed_names_function ( const translation& t, int32_t symbol );

	bool fixed_names_path ( translation& t, int32_t from, int64_t offset, int32_t aimed, stock::list < fixed_step >& steps );

	bool fixed_names_aim ( translation& t, const fixed_value& value, stock::list < fixed_step >& steps );

	bool fixed_names_known ( translation& t, const fixed_value& value, int32_t place );

	void fixed_names_parts ( translation& t, int32_t type, stock::list < object_part >& parts );

	fixed_value fixed_names_part ( translation& t, const fixed_value& whole, const object_part& part );

	int32_t fixed_names_field ( translation& t, int32_t member_type, int64_t offset );

	void fixed_names_owner ( translation& t, mangle_state& state, int32_t symbol, stock::writer& out );

	void fixed_names_aimed ( translation& t, mangle_state& state, const fixed_value& value, bool nested, stock::writer& out );

	void fixed_names_calls ( translation& t, mangle_state& state, const fixed_value& value, bool nested, stock::writer& out );

	void fixed_names_value ( translation& t, mangle_state& state, const fixed_value& value, bool nested, bool typed, stock::writer& out );

	void fixed_names_argument ( translation& t, mangle_state& state, int32_t index, spelled_type typed, stock::writer& out );

	void fixed_names_object ( translation& t, int32_t index, stock::writer& out );

	void fixed_names_write_real ( double value, stock::writer& out );

	void fixed_names_write_aimed ( translation& t, const fixed_value& value, stock::writer& out );

	void fixed_names_write_value ( translation& t, const fixed_value& value, stock::writer& out );

}