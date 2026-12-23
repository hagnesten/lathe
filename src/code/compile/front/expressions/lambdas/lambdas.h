#pragma once

#include "code/compile/front/declarations/specifiers/specifiers.h"
#include "code/compile/front/declarations/declarators/declarators.h"

namespace code {

	void lambdas_captures ( translation& t, int32_t record_index, int32_t close, int32_t& capture_default );

	void lambdas_named_capture ( translation& t, int32_t record_index, int32_t name, bool reference, int32_t place );

	void lambdas_started_capture ( translation& t, int32_t record_index, int32_t name, bool reference, bool pack, int32_t place );

	bool lambdas_started_field ( translation& t, int32_t record_index, capture& given );

	bool lambdas_signature ( translation& t, specifiers& given, declarator& named );

	void lambdas_check ( translation& t, int32_t record_index, int32_t capture_default, const declarator& named );

	void lambdas_template ( translation& t, int32_t record_index, const stock::list < template_parameter >& parameters, const token_span& needs, int32_t capture_default );

	void lambdas_plain ( translation& t, int32_t record_index, int32_t capture_default );

	void lambdas_instance ( translation& t );

	void lambdas_complete ( translation& t, int32_t record_index );

	bool lambdas_same ( const translation& t, const previewed_lambda& seen, int32_t owner, int32_t place );

	operand expressions_lambda ( translation& t );

	operand expressions_previewed ( translation& t, int32_t index );

}