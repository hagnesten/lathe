#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/guests/casting/casting.h"
#include "content/guests/turning/turning.h"
#include "image/picture/picture.h"
#include "models/lands/surveys/surveys.h"
#include "models/materials/materials.h"

#define LANDING_KIND 218
#define LANDING_SOLID 154
#define LANDING_HEIGHTS 156
#define LANDING_PICTURE 28
#define LANDING_TALLEST 32766.0f
#define LANDING_SIDE_MOST 4097
#define LANDING_DOUBLE_MOST 2049
#define LANDING_TILE 128
#define LANDING_DETAIL 0.0005f
#define LANDING_DETAIL_LEAST 0.02f
#define LANDING_SHOWN 4
#define LANDING_CHANNELS 4
#define LANDING_COATS_MOST 64
#define LANDING_TREES_MOST 2000
#define LANDING_MASK_MOST 2048
#define LANDING_RGBA 4
#define LANDING_ARGB 5
#define LANDING_KEY_GROUND 60
#define LANDING_KEY_TILE 1000
#define LANDING_KEY_TREE 10000

namespace content {

	struct guest_layer_coat {

		guest_link picture;
		guest_link bumps;
		double wide [ 2 ] = { 1.0, 1.0 };
		double offset [ 2 ] = { };
		double tint [ 3 ] = { 1.0, 1.0, 1.0 };
		double bump = 1.0;
		double metal = 0.0;
		double smooth = 0.0;
		double weight = 0.0;

	};

	struct guest_land {

		guest_turn& turn;
		const sheet& held;
		int32_t root = SHEETS_NONE;
		stock::text place;
		double size [ 3 ] = { };
		int32_t side = 0;
		stock::list < guest_layer_coat > coats;
		stock::list < image::picture > weights;
		int32_t shown [ LANDING_SHOWN ] = { CENSUS_NONE, CENSUS_NONE, CENSUS_NONE, CENSUS_NONE };
		models::land_survey ground;

	};

	bool landing_known ( const guest_part& part );

	void landing_put ( guest_turn& turn, const guest_stand& stand, uint64_t key );

	bool landing_ground ( guest_land& in, stock::text& why );

	void landing_holes ( guest_land& in, stock::list < uint8_t >& clear );

	void landing_coats ( guest_land& in );

	bool landing_coat ( guest_land& in, const guest_link& link, guest_layer_coat& out );

	void landing_weights ( guest_land& in );

	bool landing_pixels ( const guest_land& in, int64_t id, image::picture& out );

	void landing_pick ( guest_land& in );

	float landing_weight ( const guest_land& in, int32_t coat, float across, float down );

	void landing_mask ( const guest_land& in, stock::list < uint8_t >& out );

	void landing_files ( guest_land& in, bool fresh );

	void landing_material ( const guest_land& in, const guest_layer_coat& coat, models::material& out );

	void landing_picture ( const guest_land& in, const guest_link& link, const char* field, models::material& out );

	void landing_tiles ( const guest_land& in, int32_t ( &out ) [ 2 ] );

	void landing_trees ( guest_land& in, uint64_t key );

	void landing_tree ( guest_turn& turn, const guest_link& link, uint64_t key );

	void landing_side ( guest_land& in, const char* ending, const uint8_t* bytes, int64_t size );

	double landing_axis ( const sheet& held, int32_t node, const char* name, const char* axis, double otherwise );

	bool landing_bytes ( const sheet& held, int32_t node, stock::list < uint8_t >& out );

}