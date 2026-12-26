#include "models/lands/surveys/surveys.h"
#include "models/lands/measures/measures.h"
#include "content/packs/mounting/mounting.h"
#include "image/decoding/decoding.h"
#include "os/files/files/files.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"

constinit models::survey_shelf models::surveys_now;

bool models::surveys_find ( const stock::text& path, stock::shared < land_survey >& out, stock::text& why ) {

	os::file_facts facts;
	land_survey made;

	made.path = path;

	if ( os::file_look ( path, facts ) == os::file_error::NONE ) {

		made.size = facts.size;
		made.changed = facts.modified;

	}

	{

		stock::spin_hold held ( surveys_now.guard );

		if ( surveys_now.kept ) {

			const land_survey& one = *surveys_now.kept->get ( );

			if ( one.path == made.path && one.size == made.size && one.changed == made.changed ) {

				out = *surveys_now.kept;

				return true;

			}

		}

	}

	if ( !surveys_read ( path, made, why ) )
		return false;

	out = stock::shared < land_survey > ( stock::move ( made ), stock::memory_tag::ASSETS );

	stock::shared < land_survey >* fresh = stock::create < stock::shared < land_survey > > ( stock::memory_tag::ASSETS );
	stock::shared < land_survey >* old = nullptr;

	*fresh = out;

	{

		stock::spin_hold held ( surveys_now.guard );

		old = surveys_now.kept;
		surveys_now.kept = fresh;

	}

	stock::destroy ( old );

	return true;

}

void models::surveys_close ( ) {

	stock::shared < land_survey >* old = nullptr;

	{

		stock::spin_hold held ( surveys_now.guard );

		old = surveys_now.kept;
		surveys_now.kept = nullptr;

	}

	stock::destroy ( old );

}

bool models::surveys_read ( const stock::text& path, land_survey& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !content::mounting_fits ( path, DECODING_FILE_MOST, "a picture of heights", why ) )
		return false;

	if ( content::mounting_load ( path, bytes, &why ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read the picture of heights " ).add ( path ).take ( );

		return false;

	}

	return surveys_decode ( path, bytes, out, why );

}

bool models::surveys_decode ( const stock::text& path, const stock::list < uint8_t >& bytes, land_survey& out, stock::text& why ) {

	image::picture read;

	if ( measures_kind ( path ) != measure_kind::NONE )
		return measures_read ( path, bytes, out, why );

	if ( !image::decoding_read ( bytes.data ( ), bytes.count ( ), nullptr, read, why ) )
		return false;

	const int32_t sides [ 2 ] = { read.width, read.height };
	stock::list < float > heights;
	stock::list < uint8_t > clear;

	if ( read.width < 2 || read.height < 2 || read.width > SURVEY_CELLS_MOST + 1 || read.height > SURVEY_CELLS_MOST + 1 ) {

		why = stock::writer ( ).add ( "a picture of heights is 2 to " ).number ( SURVEY_CELLS_MOST + 1 ).add ( " pixels each way" ).take ( );

		return false;

	}

	heights.reserve ( read.width * read.height );
	clear.reserve ( read.width * read.height );

	for ( int32_t y = 0; y < read.height; y++ ) {

		for ( int32_t x = 0; x < read.width; x++ ) {

			float seen [ 4 ];

			read.read ( x, y, seen );
			heights.push ( stock::is_finite ( seen [ 0 ] ) ? seen [ 0 ] : 0.0f );
			clear.push ( seen [ 3 ] < 0.5f ? 1 : 0 );

		}

	}

	surveys_take ( out, sides, heights, clear );

	return true;

}

void models::surveys_take ( land_survey& out, const int32_t ( &sides ) [ 2 ], stock::list < float >& heights, const stock::list < uint8_t >& clear ) {

	bool holed = false;

	out.columns = sides [ 0 ] - 1;
	out.rows = sides [ 1 ] - 1;
	out.heights = stock::move ( heights );
	out.holes.clear ( );

	for ( uint8_t one : clear )
		holed = holed || one;

	for ( int32_t cell = 0; holed && cell < out.columns * out.rows; cell++ ) {

		int32_t at = cell / out.columns * sides [ 0 ] + cell % out.columns;

		out.holes.push ( clear [ at ] | clear [ at + 1 ] | clear [ at + sides [ 0 ] ] | clear [ at + sides [ 0 ] + 1 ] );

	}

}

bool models::surveys_open ( const land_survey& in, int32_t column, int32_t row ) {

	return !in.holes.empty ( ) && column >= 0 && row >= 0 && column < in.columns && row < in.rows && in.holes [ row * in.columns + column ] != 0;

}

float models::surveys_height ( const land_survey& in, float across, float down ) {

	int32_t column = stock::clamp ( static_cast < int32_t > ( across ), 0, in.columns - 1 );
	int32_t row = stock::clamp ( static_cast < int32_t > ( down ), 0, in.rows - 1 );
	float x = stock::clamp ( across - static_cast < float > ( column ), 0.0f, 1.0f );
	float y = stock::clamp ( down - static_cast < float > ( row ), 0.0f, 1.0f );
	const float* top = in.heights.data ( ) + row * ( in.columns + 1 ) + column;
	const float* low = top + in.columns + 1;

	return stock::lerp ( stock::lerp ( top [ 0 ], top [ 1 ], x ), stock::lerp ( low [ 0 ], low [ 1 ], x ), y );

}