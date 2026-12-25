#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/saying/mouth/mouth.h"
#include "sound/sources/clip/clip.h"

#define SENTENCE_LETTERS_MOST 2000
#define SENTENCE_DIGITS_MOST 9
#define SENTENCE_COMMA 0.18f
#define SENTENCE_STOP 0.38f
#define SENTENCE_HIGH 1.12f
#define SENTENCE_LOW 0.86f
#define SENTENCE_ASKING 1.32f

namespace sound {

	enum class sentence_end : uint8_t {

		NONE,
		COMMA,
		STOP,
		QUESTION

	};

	struct sentence_word {

		stock::text letters;
		sentence_end end = sentence_end::NONE;

	};

	struct say_settings {

		mouth_voice voice;
		float speed = 1.0f;
		int32_t rate = 24000;

	};

	void sentence_number ( int64_t value, stock::list < sentence_word >& out );

	void sentence_digits ( const stock::text& digits, stock::list < sentence_word >& out );

	void sentence_words ( const stock::text& from, stock::list < sentence_word >& out );

	bool sentence_light ( const stock::text& word );

	void sentence_phones ( const stock::list < sentence_word >& words, float speed, stock::list < spoken_phone >& out );

	bool say ( const stock::text& from, const say_settings& how, clip& out );

}