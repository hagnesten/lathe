#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/formats/xml/xml.h"
#include "stock/strings/text/text.h"
#include "films/listing/sides/sides.h"

#define MPD_LOOK 4096
#define MPD_LEVELS 3
#define MPD_DIGITS_MOST 20
#define MPD_MOMENT_MOST 0x10000000000000ll
#define MPD_LENGTH_MOST 0x100000000000ll

namespace films {

	struct mpd_place {

		const stock::xml_document* in = nullptr;
		int32_t nodes [ MPD_LEVELS ] = { };
		stock::text base;
		double start = 0.0;
		double length = 0.0;

	};

	struct mpd_moment {

		int64_t at = 0;
		int64_t length = 0;

	};

	bool mpd_is ( const char* letters, int32_t size );

	double mpd_length ( const char* from );

	const char* mpd_said ( const mpd_place& at, const char* element, const char* name );

	int32_t mpd_inside ( const mpd_place& at, const char* element, const char* child );

	const char* mpd_own ( const mpd_place& at, const char* name );

	int64_t mpd_whole ( const char* from, int64_t usual );

	bool mpd_base ( const stock::xml_document& in, int32_t node, stock::text& base );

	stock::text mpd_filled ( const char* pattern, const char* name, int64_t rate, int64_t number, int64_t time );

	bool mpd_moments ( const mpd_place& at, const char* element, int32_t count, double& scale, double& shift, stock::list < mpd_moment >& out, stock::text& why );

	bool mpd_timed ( const mpd_place& at, listing_piece& to, const mpd_moment& moment, double scale, double shift );

	bool mpd_head ( const mpd_place& at, const char* element, listing_side& to );

	bool mpd_pattern ( const mpd_place& at, listing_side& to, stock::text& why );

	bool mpd_named ( const mpd_place& at, listing_side& to, stock::text& why );

	bool mpd_single ( const mpd_place& at, listing_side& to, stock::text& why );

	bool mpd_side ( const mpd_place& at, listing_side& to, stock::text& why );

	void mpd_merge ( listing& out, const stock::list < listing_side >& more, bool first );

	bool mpd_read ( const char* letters, int32_t size, const stock::text& base, listing& out, stock::text& why );

}