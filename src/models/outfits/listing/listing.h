#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/json/json.h"

#define OUTFIT_ENDING "outfit"
#define OUTFIT_FILE_MOST 4194304
#define OUTFIT_SLOTS_MOST 64
#define OUTFIT_CHOICES_MOST 256
#define OUTFIT_SHAPES_MOST 128
#define OUTFIT_TINTS_MOST 32
#define OUTFIT_PAGE_LEAST 64
#define OUTFIT_PAGE_MOST 4096
#define OUTFIT_PAGE_USUAL 2048

namespace models {

	struct outfit_choice {

		stock::text name;
		stock::text model;
		stock::list < stock::text > hides;

	};

	struct outfit_slot {

		stock::text name;
		stock::text usual;
		stock::list < outfit_choice > choices;

	};

	struct outfit_shape {

		stock::text name;
		stock::list < stock::text > morphs;
		float usual = 0.0f;
		float low = 0.0f;
		float high = 1.0f;

	};

	struct outfit_tint {

		stock::text name;
		stock::list < stock::text > materials;
		uint32_t usual = 0xffffffu;

	};

	struct outfit {

		stock::text body;
		int32_t page = OUTFIT_PAGE_USUAL;
		stock::list < outfit_slot > slots;
		stock::list < outfit_shape > shapes;
		stock::list < outfit_tint > tints;

	};

	bool outfits_read ( const char* letters, int32_t size, outfit& out, stock::text& why );

	bool outfits_read_slot ( const stock::json_document& json, int32_t node, outfit& into, stock::text& why );

	bool outfits_read_shape ( const stock::json_document& json, int32_t node, outfit& into, stock::text& why );

	bool outfits_read_tint ( const stock::json_document& json, int32_t node, outfit& into, stock::text& why );

	void outfits_read_names ( const stock::json_document& json, int32_t node, stock::list < stock::text >& out );

	bool outfits_name_plain ( const char* name );

	bool outfits_name_free ( const outfit& in, const char* name, stock::text& why );

	int32_t outfits_slot ( const outfit& in, const char* name );

	int32_t outfits_choice ( const outfit_slot& in, const char* name );

	int32_t outfits_shape ( const outfit& in, const char* name );

	int32_t outfits_tint ( const outfit& in, const char* name );

	bool outfits_color ( const char* words, uint32_t& out );

	stock::text outfits_color_words ( uint32_t color );

	void outfits_write ( const outfit& from, stock::text& out );

	void outfits_write_names ( stock::json_writer& to, const char* key, const stock::list < stock::text >& names );

}