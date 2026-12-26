#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/guests/casting/casting.h"
#include "image/picture/picture.h"
#include "models/materials/materials.h"

#define COATING_KIND 21
#define COATING_BUILT_IN 0xF000000000000000ull
#define COATING_UNLIT_HIGH 0x650DD9526735D5B4ull
#define COATING_UNLIT_LOW 0x6B79224BC6E94025ull
#define COATING_SHINY 45
#define COATING_FLAT_FIRST 10750
#define COATING_FLAT_CLEAR 10750
#define COATING_FLAT_CUT 10751
#define COATING_FLAT_LAST 10755
#define COATING_SPARKS_PLAIN 211
#define COATING_FINISH "_finish.png"

namespace content {

	struct guest_mix {

		stock::text metal;
		stock::text smooth;
		stock::text shade;
		float scale = 1.0f;

		bool wanted ( ) const {

			return !metal.empty ( ) || !smooth.empty ( );

		}

	};

	struct guest_coat {

		models::material made;
		guest_mix mix;
		stock::list < stock::text > notes;
		stock::text why;
		bool flat = false;

	};

	struct guest_paint {

		guest_company& company;
		const sheet& held;
		const stock::text& prefix;
		guest_coat& out;
		int32_t body = SHEETS_NONE;
		int32_t saved = SHEETS_NONE;
		guest_link shader;
		bool built = false;

	};

	stock::text coating_place ( const stock::text& relative );

	stock::text coating_path ( guest_company& company, const guest_link& link, const stock::text& prefix );

	bool coating_read ( guest_company& company, int32_t file, const stock::text& prefix, guest_coat& out );

	void coating_surface ( guest_paint& read );

	void coating_clear ( guest_paint& read );

	void coating_finish ( guest_paint& read );

	void coating_glow ( guest_paint& read );

	void coating_flat ( guest_paint& read );

	bool coating_is_flat ( const guest_paint& read );

	bool coating_keyword ( const guest_paint& read, const char* word );

	int32_t coating_find ( const guest_paint& read, const char* list, const char* name );

	int32_t coating_either ( const guest_paint& read, const char* list, const char* newer, const char* older );

	double coating_real ( const guest_paint& read, const char* name, double otherwise );

	const guest_file* coating_file ( guest_paint& read, int32_t node );

	void coating_picture ( guest_paint& read, int32_t node, const char* field );

	void coating_set ( models::material& into, const char* field, const float* values, int32_t count );

	void coating_number ( models::material& into, const char* field, double value );

	void coating_choice ( models::material& into, const char* field, int32_t value );

	bool coating_mix ( const guest_mix& from, stock::list < uint8_t >& out, stock::text& why );

	bool coating_open ( const stock::text& path, image::picture& out, stock::text& why );

	void coating_at ( const image::picture& from, int32_t x, int32_t y, int32_t wide, int32_t high, float out [ 4 ] );

}