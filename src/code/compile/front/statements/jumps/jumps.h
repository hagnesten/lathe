#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	void statements_block_labels ( translation& t );

	int32_t statements_label_name ( const translation& t, int32_t name );

	int32_t statements_label ( translation& t, int32_t name, int32_t place, bool defining );

	void statements_goto ( translation& t, int32_t name, int32_t place );

	int32_t statements_shared_depth ( const stock::list < cleanup_entry >& a, const stock::list < cleanup_entry >& b );

	void statements_leave ( translation& t, int32_t value, int32_t mark, int32_t skip, int32_t place );

	void statements_deduce_result ( translation& t, int32_t type );

	int32_t statements_returned_name ( translation& t, int32_t place );

	void statements_return_object ( translation& t, operand& value, int32_t named, int32_t mark, int32_t place );

	bool statements_visible ( const translation& t, const return_site& named, const return_site& other );

	void statements_place_returned ( translation& t );

	void statements_return ( translation& t );

	void statements_return_value ( translation& t, operand value, int32_t named, int32_t mark, int32_t place );

}