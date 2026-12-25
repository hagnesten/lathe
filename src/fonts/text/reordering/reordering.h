#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/characters/parting/parting.h"
#include "stock/containers/list/list.h"
#include "fonts/text/ordering/ordering.h"
#include "fonts/text/shaping/shaping.h"

#define REORDERING_REPHA 1u
#define REORDERING_HALF 2u
#define REORDERING_BELOW 4u
#define REORDERING_ABOVE 8u
#define REORDERING_POST 16u
#define REORDERING_FRONT 32u
#define REORDERING_INITIAL 64u

namespace fonts {

	bool reordering_carries ( stock::syllable_part part );

	bool reordering_trails ( stock::syllable_part part );

	stock::syllable_part reordering_part ( const shaping_run& run, int32_t at );

	void reordering_split ( uint32_t code, order_way way, stock::list < uint32_t >& out );

	void reordering_read ( shaping_run& run, const uint32_t* codes, int32_t count, order_way way );

	int32_t reordering_end ( const shaping_run& run, int32_t from );

	void reordering_syllables ( shaping_run& run );

	int32_t reordering_until ( const shaping_run& run, int32_t from );

	bool reordering_forms ( const shaping_run& run, uint32_t script, const uint32_t* codes, int32_t count, uint32_t feature );

	letter_place reordering_place ( const shaping_run& run, const order_rules& rules, uint32_t code );

	letter_place reordering_sign ( const order_rules& rules, uint32_t code );

	int32_t reordering_base ( const shaping_run& run, const order_rules& rules, int32_t from, int32_t to, int32_t& repha );

	void reordering_sort ( shaping_run& run, int32_t from, int32_t to );

	void reordering_move ( shaping_run& run, int32_t from, int32_t to );

	void reordering_first ( shaping_run& run, const order_rules& rules, int32_t from, int32_t to );

	void reordering_want ( shaping_run& run, const order_rules& rules, int32_t from, int32_t to );

	bool reordering_halant ( const shaping_run& run, int32_t at );

	void reordering_signs ( shaping_run& run, const order_rules& rules, int32_t from, int32_t to, int32_t& base );

	int32_t reordering_repha_place ( const shaping_run& run, const order_rules& rules, int32_t from, int32_t to, int32_t base );

	void reordering_last ( shaping_run& run, const order_rules& rules, int32_t from, int32_t to );

	void reordering_stacked ( shaping_run& run, uint32_t script, int32_t from, int32_t to );

	void reordering_thai ( shaping_run& run );

	void reordering_shape ( shaping_run& run, const uint32_t* codes, int32_t count, uint32_t script );

}