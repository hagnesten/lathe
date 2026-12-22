#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/scanning/scanning.h"

#define SCORE_VERSION 1
#define SCORE_EXTENSION ".score"
#define SCORE_PARTS_MOST 256
#define SCORE_BARS_MOST 4096
#define SCORE_TEMPO_LEAST 10.0f
#define SCORE_TEMPO_MOST 1000.0f
#define SCORE_FADE_MOST 60.0f
#define SCORE_ALIGNS 4
#define SCORE_ANY "any"
#define SCORE_NEAR 0.000001

namespace sound {

	enum class score_align : int32_t {

		NOW,
		BEAT,
		BAR,
		END

	};

	struct score_tempo {

		int32_t bar = 0;
		float tempo = 120.0f;

	};

	struct score_layer {

		stock::text name;
		stock::text path;
		float decibels = 0.0f;

	};

	struct score_part {

		stock::text name;
		int32_t bars = 0;
		int32_t beats = 4;
		float decibels = 0.0f;
		stock::text then;
		bool once = false;
		stock::list < score_tempo > tempos;
		stock::list < score_layer > layers;

	};

	struct score_way {

		stock::text from;
		stock::text to;
		score_align at = score_align::BAR;
		float fade = 0.0f;

	};

	struct score_hit {

		stock::text name;
		stock::text path;
		score_align at = score_align::BEAT;
		float decibels = 0.0f;

	};

	struct score {

		stock::text bus;
		float tempo = 120.0f;
		int32_t beats = 4;
		stock::list < score_part > parts;
		stock::list < score_way > ways;
		stock::list < score_hit > hits;

	};

	struct score_place {

		int32_t bar = 0;
		double beat = 0.0;
		float tempo = 0.0f;

	};

	extern const char* const score_aligns [ SCORE_ALIGNS ];

	bool score_read ( const char* letters, int32_t size, score& out, stock::text& why );

	bool score_read_line ( stock::lines_scan& reader, score& out );

	bool score_read_part ( stock::lines_scan& reader, score& out );

	bool score_read_layer ( stock::lines_scan& reader, score& out );

	bool score_read_tempo ( stock::lines_scan& reader, score& out );

	bool score_read_way ( stock::lines_scan& reader, score& out );

	bool score_read_hit ( stock::lines_scan& reader, score& out );

	bool score_read_file ( stock::lines_scan& reader, stock::text& out );

	bool score_read_align ( stock::lines_scan& reader, score_align& out );

	bool score_check ( const score& made, stock::text& why );

	int32_t score_find_part ( const score& from, const stock::text& name );

	int32_t score_find_hit ( const score& from, const stock::text& name );

	score_way score_find_way ( const score& from, const stock::text& now, const stock::text& to );

	double score_beat_seconds ( const score_part& part, double beat );

	double score_seconds ( const score_part& part );

	score_place score_find_place ( const score_part& part, double seconds );

	double score_next ( const score_part& part, double seconds, score_align align );

}