#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	bool signatures_named ( int32_t name );

	int32_t signatures_emission ( const translation& t );

	void signatures_around ( const stock::writer& around, stock::writer& out );

	void signatures_parameter ( const translation& t, int32_t pattern, int64_t index, stock::writer& out );

	void signatures_type ( const translation& t, int32_t type, int32_t pattern, const stock::writer& around, stock::writer& out );

	void signatures_plain ( const translation& t, int32_t type, int32_t pattern, stock::writer& out );

	void signatures_parameters ( const translation& t, int32_t type, int32_t pattern, int32_t pack, stock::writer& out );

	void signatures_qualifiers ( uint8_t qualifiers, stock::writer& out );

	void signatures_character ( const type_table& table, type_kind kind, int64_t value, stock::writer& out );

	void signatures_digits ( bool negatives, int64_t value, stock::writer& out );

	void signatures_enumerator ( const translation& t, int32_t type, int64_t value, stock::writer& out );

	void signatures_member ( const translation& t, int32_t type, int64_t value, stock::writer& out );

	void signatures_value ( const translation& t, int32_t type, int64_t value, stock::writer& out );

	void signatures_arguments ( const translation& t, const template_argument* arguments, int32_t count, int32_t pattern, stock::writer& out );

	void signatures_scope ( const translation& t, int32_t scope, stock::writer& out );

	void signatures_inside ( const translation& t, int32_t scope, stock::writer& out );

	void signatures_name ( const translation& t, int32_t function_index, stock::writer& out );

	void signatures_function ( const translation& t, int32_t function_index, stock::writer& out );

	void signatures_bound ( const translation& t, int32_t template_index, int32_t first, int32_t count, stock::writer& out );

	void signatures_bindings ( const translation& t, int32_t scope, stock::writer& out );

	void signatures_whole ( translation& t, int32_t emission, bool conventions, stock::writer& out );

	operand signatures_read ( translation& t );

}