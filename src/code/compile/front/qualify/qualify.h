#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	struct resolved {

		int32_t symbol = -1;
		symbol_kind kind = symbol_kind::NONE;
		int32_t type = 0;
		int32_t scope = -1;
		int32_t name = -1;
		int32_t place = 0;
		bool qualified = false;
		bool has_arguments = false;
		stock::list < template_argument > arguments;
		int64_t value = 0;
		int32_t pack_element = -1;
		int32_t object = -1;
		bool declares = false;

	};

	bool qualify_decltype_head ( const translation& t );

	int32_t qualify_decltype ( translation& t );

	void qualify_skip_dependent ( translation& t );

	bool qualify_called_with ( const translation& t );

	bool qualify_with_arguments ( translation& t, resolved& out );

	void qualify_uncover ( const translation& t, resolved& named );

	bool qualify_later ( const translation& t, int32_t found, int32_t place );

	bool qualify_parse ( translation& t, resolved& out, bool quiet );

	int32_t qualify_injected ( const translation& t, int32_t found );

	bool qualify_names_class ( const translation& t, int32_t template_index );

	bool qualify_deduces ( const translation& t, int32_t template_index );

	bool qualify_type ( translation& t, int32_t& type );

	bool qualify_starts_type ( translation& t );

	int32_t qualify_operator_name ( translation& t );

	int32_t qualify_scope_of_type ( translation& t, int32_t type );

	int32_t qualify_scope_of_symbol ( translation& t, int32_t symbol );

	int32_t qualify_pack_index ( const translation& t, int32_t symbol );

	bool qualify_symbol_value ( translation& t, int32_t symbol, resolved& out );

	bool qualify_indexed ( translation& t, int32_t symbol, resolved& out );

}