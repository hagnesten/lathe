#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/formats/json/json.h"
#include "stock/strings/text/text.h"
#include "image/picture/picture.h"
#include "image/aseprite/reading/reading.h"

#define ATLAS_LETTERS_MOST 67108864ll
#define ATLAS_CELS "lathe cels"
#define ATLAS_CELS_MOST 4096
#define ATLAS_DURATION 100
#define ATLAS_PAGES_MOST 256
#define ATLAS_PIVOT_MOST 16.0
#define ATLAS_PIVOT_SLACK 0.0001
#define ATLAS_DURATION_MOST 65535

namespace image {

	struct atlas_box {

		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;

	};

	struct atlas_frame {

		stock::text name;
		atlas_box from;
		atlas_box to;
		int32_t width = 0;
		int32_t height = 0;
		int32_t duration = ATLAS_DURATION;
		int32_t page = 0;
		int32_t turn = 0;
		double pivot [ 2 ] = { 0.5, 0.5 };

	};

	struct atlas {

		stock::text image;
		stock::list < stock::text > pages;
		stock::list < stock::text > more;
		int32_t width = 0;
		int32_t height = 0;
		double base [ 2 ] = { 0.0, 0.0 };
		bool pinned = false;
		stock::list < atlas_frame > frames;
		stock::list < aseprite_tag > tags;

	};

	struct atlas_number {

		int32_t frame = 0;
		int32_t number = 0;

	};

	bool atlas_ending ( const stock::text& path );

	bool atlas_read ( const char* letters, int64_t size, atlas& out, stock::text& why );

	bool atlas_cels_read ( const char* letters, int32_t size, atlas& out, stock::text& why );

	bool atlas_page_read ( const stock::json_document& json, int32_t frames, const char* picture, atlas& out, stock::text& why );

	void atlas_more_read ( const stock::json_document& json, int32_t meta, atlas& out );

	bool atlas_join ( atlas& into, const atlas& from, stock::text& why );

	bool atlas_settle ( atlas& out, stock::text& why );

	void atlas_gather ( atlas& out );

	bool atlas_fail ( const stock::text& name, const char* what, stock::text& why );

	bool atlas_whole ( const stock::json_document& json, int32_t object, const char* name, int32_t& out );

	bool atlas_box_read ( const stock::json_document& json, int32_t object, atlas_box& out );

	bool atlas_frame_read ( const stock::json_document& json, int32_t node, atlas_frame& out, stock::text& why );

	bool atlas_region_read ( const stock::json_document& json, int32_t node, int32_t region, atlas_frame& out, stock::text& why );

	bool atlas_tags_read ( const stock::json_document& json, int32_t tags, atlas& out, stock::text& why );

	int32_t atlas_stem ( const stock::text& name, int32_t& number );

	void atlas_tags_named ( atlas& out );

	int32_t atlas_frame_named ( const atlas& from, const char* name );

	bool atlas_cut ( const atlas_frame& frame, const picture* sheets, int32_t count, uint8_t* out );

	bool atlas_frames ( const atlas& from, const picture* sheets, int32_t count, aseprite_file& out, stock::text& why );

	bool atlas_picture ( const atlas& from, const picture* sheets, int32_t count, const char* name, picture& out, stock::text& why );

}