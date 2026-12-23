#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/vectors/vectors.h"
#include "physics/breaking/cuts/cuts.h"

#define RECIPES_WAYS 6
#define RECIPES_WHOLE 1.0e6f

namespace physics {

	inline constexpr const char* recipes_ways [ RECIPES_WAYS ] = { "shards", "slabs", "bricks", "wedges", "knife", "join" };

	bool recipes_read ( const char* from, stock::list < cut_step >& out, stock::text& why );

	bool recipes_step ( const stock::text& from, cut_step& out, stock::text& why );

	bool recipes_word ( const stock::text& name, const stock::text& value, cut_step& out );

	bool recipes_vector ( const stock::text& from, stock::vector3& out );

	stock::text recipes_write ( const stock::list < cut_step >& steps );

	void recipes_write_step ( const cut_step& step, stock::writer& out );

	void recipes_write_vector ( const char* name, stock::vector3 value, stock::writer& out );

	void recipes_write_value ( float value, stock::writer& out );

}