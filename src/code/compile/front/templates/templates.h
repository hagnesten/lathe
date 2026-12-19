#pragma once

#include "code/compile/front/unit/unit.h"

#define TEMPLATES_PLACEHOLDER -2

namespace code {

	void templates_declaration ( translation& t );

	bool templates_parameters ( translation& t, stock::list < template_parameter >& out );

	bool templates_arguments ( translation& t, int32_t template_index, stock::list < template_argument >& out );

	bool templates_argument_list ( translation& t, stock::list < template_argument >& raw );

	bool templates_one_argument ( translation& t, template_argument& out );

	bool templates_close ( translation& t );

	bool templates_expansion ( translation& t, int32_t start, int32_t end, int32_t& pack, int32_t& length );

	bool templates_normalize ( translation& t, int32_t template_index, const stock::list < template_argument >& raw, stock::list < template_argument >& out, int32_t place );

	int32_t templates_instantiate ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place );

	int32_t templates_bind ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count );

	int32_t templates_bind_placeholders ( translation& t, int32_t template_index, const template_argument* known, const uint8_t* is_known );

	bool templates_match_arguments ( translation& t, const template_argument* pattern, int32_t pattern_count, const template_argument* actual, int32_t actual_count, stock::list < template_argument >& bound, stock::list < uint8_t >& known );

	bool templates_deduce ( translation& t, int32_t pattern, int32_t actual, stock::list < template_argument >& bound, stock::list < uint8_t >& known );

	bool templates_pattern ( translation& t, int32_t partial, stock::list < template_argument >& out );

	int32_t templates_choose_partial ( translation& t, int32_t primary, const template_argument* arguments, int32_t count, stock::list < template_argument >& bound );

	bool templates_more_special ( translation& t, int32_t a, int32_t b );

	int32_t templates_function ( translation& t, int32_t template_index, const template_argument* explicit_arguments, int32_t explicit_count, const operand* arguments, int32_t count, int32_t place );

	int32_t templates_function_instance ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place );

	int32_t templates_pack_of ( translation& t, int32_t type );

	bool templates_deduce_argument ( translation& t, int32_t pattern, const operand& argument, stock::list < template_argument >& bound, stock::list < uint8_t >& known );

	bool templates_function_pattern ( translation& t, int32_t template_index, const template_argument* known, const uint8_t* is_known, int32_t& type, int32_t& pack_position );

	int32_t templates_specialize_record ( translation& t, int32_t template_index, const stock::list < template_argument >& raw, int32_t place );

	int32_t templates_register_function ( translation& t, int32_t template_index, const stock::list < template_argument >& raw, int32_t place );

	void templates_save ( translation& t, stock::list < pack_index >& packs, int32_t& at, int32_t& current, bool& pattern, bool& angle, int32_t& split, bool& discard );

	void templates_restore ( translation& t, stock::list < pack_index >& packs, int32_t at, int32_t current, bool pattern, bool angle, int32_t split, bool discard );

}