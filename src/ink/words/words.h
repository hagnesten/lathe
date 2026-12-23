#pragma once

#include "stock/essentials/integers/integers.h"
#include "ink/drawing/drawing.h"

#define WORDS_COLORS 148
#define WORDS_POINTS_MOST 1048576

namespace ink {

	struct word_reader {

		const char* at = nullptr;
		const char* end = nullptr;

	};

	struct word_color {

		const char* name;
		uint32_t value;

	};

	extern const word_color words_colors [ WORDS_COLORS ];

	word_reader words_begin ( const char* letters );

	void words_skip ( word_reader& reader );

	bool words_take ( word_reader& reader, char letter );

	bool words_starts ( word_reader& reader, const char* word );

	bool words_real ( word_reader& reader, float& out );

	bool words_flag ( word_reader& reader, bool& out );

	bool words_length ( word_reader& reader, float whole, float& out );

	float words_share ( const char* letters, float fallback );

	bool words_hex ( word_reader& reader, float* out );

	bool words_parts ( word_reader& reader, float* out, bool turned );

	float words_hue ( float low, float high, float turn );

	bool words_color ( word_reader& reader, float* out );

	bool words_transform ( const char* letters, fonts::placement& out );

	bool words_path ( const char* letters, path& out );

	void words_corners ( const char* letters, bool closed, path& out );

}