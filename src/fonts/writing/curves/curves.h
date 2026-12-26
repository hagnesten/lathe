#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "fonts/file/view/view.h"
#include "fonts/outline/path/path.h"
#include "fonts/writing/styling/styling.h"

#define CURVES_HEAD 4
#define CURVES_MOVE 21
#define CURVES_LINE 5
#define CURVES_BEND 8
#define CURVES_END 14
#define CURVES_WIDE 29

namespace fonts {

	void curves_shares ( const styling& made, const view& store, stock::list < float >& out );

	double curves_advance ( const styling& made, uint32_t glyph );

	void curves_letter ( const outline& shape, stock::list < uint8_t >& out );

	bool curves_write ( styling& made, stock::list < uint8_t >& out );

}