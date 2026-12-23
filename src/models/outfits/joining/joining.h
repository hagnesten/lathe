#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/matrices/matrices.h"
#include "models/model/model.h"
#include "models/outfits/listing/listing.h"
#include "models/outfits/wearing/wearing.h"

#define OUTFIT_BIND_SAME 0.00001f

namespace models {

	bool outfits_load ( const stock::text& path, model& out, stock::text& why );

	bool outfits_file ( const stock::text& path, outfit& out, stock::text& why );

	bool outfits_make ( const outfit& of, const outfit_worn& worn, const stock::text& folder, model& out, stock::text& why );

	void outfits_side_files ( const stock::text& path, stock::list < stock::text >& out );

	void outfits_side_file ( const stock::text& folder, const stock::text& piece, stock::list < stock::text >& out );

	bool outfits_rests_on ( const stock::text& full, const stock::text& changed );

	bool outfits_hidden ( const outfit& of, const outfit_worn& worn, int32_t own, const stock::text& material );

	void outfits_hide ( const outfit& of, const outfit_worn& worn, int32_t own, model& from );

	void outfits_tint ( const outfit& of, const outfit_worn& worn, model& from );

	bool outfits_join ( model& into, const model& from, stock::text& why );

	void outfits_nodes ( model& into, const model& from, stock::list < int32_t >& places );

	int32_t outfits_node ( model& into, const model& from, int32_t node, int32_t before, int32_t depth, stock::list < int32_t >& places );

	void outfits_points ( model& into, const model& from, const stock::list < int32_t >& places );

	void outfits_rigid ( model& into, const model& from, int32_t base, const stock::list < int32_t >& places );

	int32_t outfits_joint ( model_skin& into, int32_t node, const stock::matrix4& inverse_bind );

	void outfits_shape ( const outfit& of, const outfit_worn& worn, model& made );

	float outfits_shaped ( const outfit& of, const outfit_worn& worn, const stock::text& morph, bool& found );

	void outfits_shape_one ( const model_morph& morph, float weight, model& made );

	void outfits_tidy ( model& made );

}