#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/vectors/vectors.h"
#include "physics/breaking/shards/shards.h"

#define CUTS_STEPS_MOST 256
#define CUTS_JITTER 0.8f
#define CUTS_ALIKE 0.001f
#define CUTS_CORNERS 8

namespace physics {

	enum class cut_way : uint32_t {

		SHARDS = 0,
		SLABS = 1,
		BRICKS = 2,
		WEDGES = 3,
		KNIFE = 4,
		JOIN = 5

	};

	struct cut_step {

		cut_way way = cut_way::SHARDS;
		int32_t piece = -1;
		int32_t with = -1;
		int32_t count = 12;
		uint32_t seed = 1;
		stock::vector3 along = { 0.0f, 1.0f, 0.0f };
		stock::vector3 at;
		stock::vector3 size = { 0.4f, 0.2f, 0.2f };
		float uneven = 0.0f;
		float shift = 0.5f;

		bool operator== ( const cut_step& other ) const = default;

	};

	struct cut_plane {

		stock::vector3 normal;
		float offset = 0.0f;
		int32_t side = 0;

	};

	struct cut_cell {

		stock::list < cut_plane > planes;

	};

	struct cut_span {

		float low = 0.0f;
		float high = 0.0f;

	};

	struct cut_meeting {

		int32_t side = 0;
		int32_t piece = 0;
		float area = 0.0f;
		stock::vector3 across;

	};

	bool cuts_build ( const fill_surface& from, const stock::list < cut_step >& steps, shard_set& out, stock::text& why );

	void cuts_split ( stock::list < shard_piece >& pieces, int32_t which, const cut_step& how, int32_t& sides );

	bool cuts_join ( stock::list < shard_piece >& pieces, int32_t a, int32_t b );

	void cuts_cells ( const shard_piece& of, const cut_step& how, int32_t& sides, stock::list < cut_cell >& out );

	void cuts_slabs ( const cut_span& span, stock::vector3 along, const cut_step& how, int32_t& sides, stock::list < cut_cell >& out );

	void cuts_wedges ( const shard_piece& of, const cut_step& how, int32_t& sides, stock::list < cut_cell >& out );

	void cuts_bricks ( const shard_piece& of, const cut_step& how, int32_t& sides, stock::list < cut_cell >& out );

	cut_span cuts_span ( const shard_piece& of, stock::vector3 along );

	int32_t cuts_whole ( float far );

	void cuts_lumps ( shard_piece& of, stock::list < shard_piece >& out );

	void cuts_neighbors ( shard_set& of );

	float cuts_shared ( const stock::list < shard_face >& a, const stock::list < shard_face >& b, int32_t side, stock::vector3 normal );

	float cuts_overlap ( const stock::vector2* a, const stock::vector2* b );

	stock::vector3 cuts_across ( const shard_face& face );

}