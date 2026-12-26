#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "image/picture/picture.h"
#include "models/model/model.h"
#define WEAVE_CUT 0.5f
#define WEAVE_CLEAR 250
#define WEAVE_DIELECTRIC 0.04f
#define WEAVE_LEAST 0.000001f

namespace models {

	enum class weave_part : int32_t {

		RED,
		GREEN,
		BLUE,
		ALPHA,
		GRAY

	};

	struct weave_thread {

		int32_t image = -1;
		weave_part part = weave_part::GRAY;
		bool over = false;

	};

	struct weave_gloss {

		float diffuse [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float specular [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float gloss = 1.0f;
		int32_t diffuse_image = -1;
		int32_t gloss_image = -1;

	};

	bool weaving_open ( const model& made, int32_t image, image::picture& out );

	bool weaving_level ( image::picture& changed, int32_t width, int32_t height );

	uint8_t weaving_value ( const uint8_t* pixel, const weave_thread& from );

	stock::text weaving_name ( const model& made, const weave_thread& a, const weave_thread& b );

	int32_t weaving_known ( const model& made, const stock::text& name );

	int32_t weaving_keep ( model& made, const stock::text& name, const image::picture& from );

	int32_t weaving_finish ( model& made, const weave_thread& rough, const weave_thread& metal );

	int32_t weaving_cover ( model& made, int32_t color, const weave_thread& clear, bool& cuts );

	bool weaving_cuts ( const image::picture& from );

	void weaving_metal ( const float* diffuse, const float* specular, float* color, float& metal );

	void weaving_gloss ( model& made, const weave_gloss& from, const stock::text& name, model_part& part );

	void weaving_prune ( model& made );

}