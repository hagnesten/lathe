#pragma once

#include "code/compile/front/expand/expand.h"

#define PREPROCESSED_MOST_EMPTY_LINES 8

namespace code {

	bool preprocessed_apart ( const piece& before, const piece& after );

	void preprocessed_move ( const expander& from, const piece& to, bool markers, int32_t& file, int32_t& line, stock::writer& out );

	void preprocessed_layer ( const expand_layers& layers, bool packs, int32_t token, int32_t& next, int32_t& file, stock::writer& out );

	void preprocessed_write ( const expander& from, bool markers, stock::writer& out );

}