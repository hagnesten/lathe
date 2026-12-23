#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"
#include "models/model/model.h"

#define OUTFIT_TILE_LEAST 8
#define OUTFIT_SPAN_MOST 4
#define OUTFIT_EDGE 0.0005f
#define OUTFIT_PICTURES 5

namespace models {

	enum class outfit_layer : int32_t {

		COLOR,
		BUMPS,
		FINISH,
		GLOW,
		SHADE,
		COUNT

	};

	struct outfit_look {

		model_part part;
		stock::list < int32_t > parts;
		float low [ 2 ] = { 0.0f, 0.0f };
		float high [ 2 ] = { 1.0f, 1.0f };
		int32_t off [ 2 ] = { 0, 0 };
		int32_t span = 1;
		int32_t side = OUTFIT_TILE_LEAST;
		int32_t at [ 2 ] = { 0, 0 };

	};

	struct outfit_page {

		int32_t side = 0;
		float glow = 0.0f;
		bool wanted [ OUTFIT_PICTURES ] = { };
		stock::list < outfit_look > looks;
		stock::list < image::picture > pictures;

	};

	void outfits_page ( model& made, int32_t most );

	int32_t outfits_picture ( const model_part& part, outfit_layer layer );

	bool outfits_alike ( const model_part& a, const model_part& b );

	void outfits_looks ( const model& made, stock::list < outfit_look >& out );

	void outfits_reach ( const model& made, stock::list < outfit_look >& looks );

	void outfits_shared ( const model& made, stock::list < outfit_look >& looks );

	void outfits_pictures ( const model& made, stock::list < image::picture >& out );

	void outfits_sizes ( outfit_page& page, int32_t most );

	void outfits_layout ( outfit_page& page );

	void outfits_wanted ( outfit_page& page );

	int32_t outfits_border ( int32_t side );

	int32_t outfits_cell ( const outfit_look& look );

	void outfits_plain ( const outfit_page& page, const outfit_look& look, outfit_layer layer, const uint8_t* read, uint8_t* out );

	bool outfits_paint ( const outfit_page& page, outfit_layer layer, image::picture& out );

	bool outfits_paint_look ( const outfit_page& page, const outfit_look& look, outfit_layer layer, image::picture& out );

	void outfits_move ( model& made, const outfit_page& page );

	void outfits_merge ( model& made, const outfit_page& page, const int32_t* pictures );

	void outfits_images ( model& made );

}