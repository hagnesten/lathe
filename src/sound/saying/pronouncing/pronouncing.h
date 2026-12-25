#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/saying/phones/phones.h"

namespace sound {

	bool pronouncing_vowel ( char letter );

	bool pronouncing_after ( const stock::text& word, int32_t at, const char* wanted );

	bool pronouncing_before ( const stock::text& word, int32_t at, const char* wanted );

	bool pronouncing_read ( const char* names, stock::list < phone >& out );

	bool pronouncing_known ( const stock::text& word, stock::list < phone >& out );

	void pronouncing_word ( const stock::text& word, stock::list < phone >& out );

}