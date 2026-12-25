#pragma once

#include "gui/languages/strings/strings.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

#define DISGUISING_LONG "en-XA"
#define DISGUISING_TURNED "ar-XB"
#define DISGUISING_LETTERS 52
#define DISGUISING_SHORT 10
#define DISGUISING_TURN 0x202E
#define DISGUISING_TURN_END 0x202C

namespace gui {

	extern const uint16_t disguising_letters [ DISGUISING_LETTERS ];

	bool disguising_is ( const char* code );

	bool disguising_table ( const language_table& from, const char* code, language_table& out );

	void disguising_offer ( const language_set& set, stock::list < stock::text >& codes, stock::list < stock::text >& names );

	const char* disguising_name ( const char* code );

	stock::text disguising_long ( const stock::text& words );

	stock::text disguising_turned ( const stock::text& words );

	int32_t disguising_place ( const stock::text& words, int32_t at );

}