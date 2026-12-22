#include "models/materials/materials.h"
#include "content/packs/mounting/mounting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const models::material_field models::material_fields [ MATERIAL_FIELDS ] = {

	{ "color", material_kind::COLOR, __builtin_offsetof ( material, color ), 4, 0.0f, 1.0f, "Multiplies the picture, and each mesh's own color" },
	{ "picture", material_kind::PICTURE, 0, 1, 0.0f, 0.0f, "The surface's color" },
	{ "metal", material_kind::NUMBER, __builtin_offsetof ( material, metal ), 1, 0.0f, 1.0f, "0 for paint, wood or stone, 1 for bare metal" },
	{ "rough", material_kind::NUMBER, __builtin_offsetof ( material, rough ), 1, 0.0f, 1.0f, "0 for a mirror finish, 1 for chalk" },
	{ "finish", material_kind::PICTURE, 2, 1, 0.0f, 0.0f, "Its green multiplies rough and its blue multiplies metal" },
	{ "bumps", material_kind::PICTURE, 1, 1, 0.0f, 0.0f, "A normal map, with green pointing up" },
	{ "bump_scale", material_kind::NUMBER, __builtin_offsetof ( material, bump_scale ), 1, -16.0f, 16.0f, "How deep the bumps look; below 0 turns them inside out" },
	{ "glow", material_kind::COLOR, __builtin_offsetof ( material, glow ), 4, 0.0f, 1.0f, "Light the surface gives off on its own" },
	{ "glow_strength", material_kind::NUMBER, __builtin_offsetof ( material, glow_strength ), 1, 0.0f, 10000.0f, "Multiplies the glow; above 1 it can bloom" },
	{ "glow_picture", material_kind::PICTURE, 3, 1, 0.0f, 0.0f, "Where it glows, and in what color" },
	{ "shade", material_kind::PICTURE, 4, 1, 0.0f, 0.0f, "How open each place is to light from all around, in its red" },
	{ "shade_strength", material_kind::NUMBER, __builtin_offsetof ( material, shade_strength ), 1, 0.0f, 1.0f, "How much the shade picture darkens" },
	{ "tiling", material_kind::NUMBER, __builtin_offsetof ( material, tiling ), 2, -10000.0f, 10000.0f, "How many times the pictures repeat across and down" },
	{ "offset", material_kind::NUMBER, __builtin_offsetof ( material, offset ), 2, -10000.0f, 10000.0f, "Slides the pictures; 1 is a whole picture" },
	{ "cutout", material_kind::NUMBER, __builtin_offsetof ( material, cutout ), 1, 0.0f, 1.0f, "Parts less opaque than this are cut away" },
	{ "blend", material_kind::CHOICE, __builtin_offsetof ( material, blend ), 1, 0.0f, 0.0f, "Solid, see-through by its opacity, or added over what is behind", { "solid", "see_through", "add" } },
	{ "sides", material_kind::CHOICE, __builtin_offsetof ( material, sides ), 1, 0.0f, 0.0f, "Which sides of a see-through or added surface show; a solid one shows both", { "front", "both" } }

};

bool models::material_is ( const stock::text& path ) {

	return stock::equal_folded ( stock::path_extension ( path ).get ( ), &MATERIAL_ENDING [ 1 ] );

}

int32_t models::material_field_find ( const char* name ) {

	stock::text wanted ( name );

	for ( int32_t i = 0; i < MATERIAL_FIELDS; i++ )
		if ( wanted == material_fields [ i ].name )
			return i;

	return -1;

}

bool models::material_field_read ( const stock::lines_document& read, int32_t line, int32_t field, material& out ) {

	const material_field& known = material_fields [ field ];

	if ( stock::lines_tokens ( read, line ) != known.count + 1 )
		return false;

	if ( known.kind == material_kind::CHOICE ) {

		for ( int32_t i = 0; i < MATERIAL_CHOICES && known.choices [ i ]; i++ ) {

			if ( !stock::lines_word_is ( read, line, 1, known.choices [ i ] ) )
				continue;

			stock::bytes_copy ( reinterpret_cast < uint8_t* > ( &out ) + known.offset, &i, 4 );
			out.set |= 1u << field;

			return true;

		}

		return false;

	}

	if ( known.kind == material_kind::PICTURE ) {

		const stock::lines_token* named = stock::lines_token_at ( read, line, 1 );

		if ( named->kind != stock::lines_kind::TEXT )
			return false;

		out.pictures [ known.offset ] = stock::text ( stock::lines_letters ( read, named ), named->text_size );
		out.set |= 1u << field;

		return true;

	}

	float* into = reinterpret_cast < float* > ( reinterpret_cast < uint8_t* > ( &out ) + known.offset );

	for ( int32_t i = 0; i < known.count; i++ ) {

		const stock::lines_token* one = stock::lines_token_at ( read, line, i + 1 );

		if ( one->kind != stock::lines_kind::NUMBER || stock::is_nan ( one->number ) )
			return false;

		into [ i ] = stock::clamp ( static_cast < float > ( one->number ), known.least, known.most );

	}

	out.set |= 1u << field;

	return true;

}

void models::material_field_write ( const material& from, int32_t field, stock::lines_writer& out ) {

	const material_field& known = material_fields [ field ];
	const uint8_t* at = reinterpret_cast < const uint8_t* > ( &from ) + known.offset;

	stock::lines_word ( out, known.name );

	if ( known.kind == material_kind::CHOICE )
		stock::lines_word ( out, known.choices [ *reinterpret_cast < const int32_t* > ( at ) ] );
	else if ( known.kind == material_kind::PICTURE )
		stock::lines_text ( out, from.pictures [ known.offset ].get ( ), from.pictures [ known.offset ].size ( ) );
	else
		for ( int32_t i = 0; i < known.count; i++ )
			stock::lines_number ( out, reinterpret_cast < const float* > ( at ) [ i ] );

	stock::lines_end ( out );

}

void models::material_field_copy ( const material& from, int32_t field, material& into ) {

	const material_field& known = material_fields [ field ];

	if ( known.kind == material_kind::PICTURE )
		into.pictures [ known.offset ] = from.pictures [ known.offset ];
	else
		stock::bytes_copy ( reinterpret_cast < uint8_t* > ( &into ) + known.offset, reinterpret_cast < const uint8_t* > ( &from ) + known.offset, known.count * 4 );

}

const models::material_knob* models::material_knob_find ( const material& from, const stock::text& name ) {

	for ( const material_knob& one : from.knobs )
		if ( one.name == name )
			return &one;

	return nullptr;

}

void models::material_knob_put ( material& into, const material_knob& one ) {

	for ( material_knob& held : into.knobs ) {

		if ( !( held.name == one.name ) )
			continue;

		held = one;

		return;

	}

	into.knobs.push ( one );

}

bool models::material_knob_read ( const stock::lines_document& read, int32_t line, material& out ) {

	const stock::lines_token* name = stock::lines_token_at ( read, line, 1 );
	const stock::lines_token* first = stock::lines_token_at ( read, line, 2 );
	int32_t count = stock::lines_tokens ( read, line ) - 2;
	material_knob made;

	if ( !name || !first || name->kind != stock::lines_kind::WORD || count > 4 || out.knobs.count ( ) >= MATERIAL_KNOBS_MOST )
		return false;

	made.name = stock::text ( stock::lines_letters ( read, name ), name->text_size );

	if ( first->kind == stock::lines_kind::TEXT ) {

		made.picture = stock::text ( stock::lines_letters ( read, first ), first->text_size );
		material_knob_put ( out, made );

		return count == 1;

	}

	for ( int32_t i = 0; i < count; i++ ) {

		const stock::lines_token* one = stock::lines_token_at ( read, line, i + 2 );

		if ( one->kind != stock::lines_kind::NUMBER || stock::is_nan ( one->number ) )
			return false;

		made.values [ i ] = static_cast < float > ( one->number );

	}

	made.count = count;
	material_knob_put ( out, made );

	return true;

}

void models::material_knob_write ( const material_knob& from, stock::lines_writer& out ) {

	stock::lines_word ( out, "set" );
	stock::lines_word ( out, from.name.get ( ) );

	if ( from.count == 0 )
		stock::lines_text ( out, from.picture.get ( ), from.picture.size ( ) );

	for ( int32_t i = 0; i < from.count; i++ )
		stock::lines_number ( out, from.values [ i ] );

	stock::lines_end ( out );

}

bool models::material_parse ( const char* letters, int32_t size, material& out, stock::text& why ) {

	stock::lines_document read;

	out = material ( );

	if ( !stock::lines_read ( letters, size, read ) ) {

		why = stock::text ( stock::writer ( ).add ( "line " ).number ( read.line ).add ( ": " ).add ( read.problem ).get ( ) );

		return false;

	}

	const stock::lines_token* version = stock::lines_token_at ( read, 0, 2 );

	if ( !stock::lines_word_is ( read, 0, 0, "lathe" ) || !stock::lines_word_is ( read, 0, 1, "material" ) || !version || version->integer != 1 ) {

		why = stock::text ( "it does not start with lathe material 1" );

		return false;

	}

	for ( int32_t line = 1; line < stock::lines_count ( read ); line++ ) {

		const stock::lines_token* first = stock::lines_token_at ( read, line, 0 );
		const stock::lines_token* second = stock::lines_token_at ( read, line, 1 );
		stock::text word ( stock::lines_letters ( read, first ), first->text_size );
		int32_t field = material_field_find ( word.get ( ) );
		bool named = word == "from" || word == "code";

		if ( named && second && second->kind == stock::lines_kind::TEXT ) {

			( word == "from" ? out.from : out.code ) = stock::text ( stock::lines_letters ( read, second ), second->text_size );

			continue;

		}

		if ( field >= 0 ? material_field_read ( read, line, field, out ) : word == "set" && material_knob_read ( read, line, out ) )
			continue;

		why = stock::text ( stock::writer ( ).add ( "line " ).number ( read.lines [ line ].number ).add ( ": " ).add ( word ).add ( field >= 0 || named || word == "set" ? " has the wrong values" : " is not part of a material" ).get ( ) );

		return false;

	}

	return true;

}

stock::text models::material_text ( const material& from ) {

	stock::lines_writer out;

	out.out.add ( "lathe material 1\n" );

	if ( !from.from.empty ( ) ) {

		stock::lines_word ( out, "from" );
		stock::lines_text ( out, from.from.get ( ), from.from.size ( ) );
		stock::lines_end ( out );

	}

	for ( int32_t i = 0; i < MATERIAL_FIELDS; i++ )
		if ( from.set & 1u << i )
			material_field_write ( from, i, out );

	if ( !from.code.empty ( ) ) {

		stock::lines_word ( out, "code" );
		stock::lines_text ( out, from.code.get ( ), from.code.size ( ) );
		stock::lines_end ( out );

	}

	for ( const material_knob& one : from.knobs )
		material_knob_write ( one, out );

	return stock::text ( out.out.get ( ), out.out.size ( ) );

}

bool models::material_load ( const stock::text& root, const stock::text& path, material& out, stock::list < stock::text >& chain, stock::text& why ) {

	stock::text file = stock::path_normalize ( stock::path_is_absolute ( path ) || root.empty ( ) ? path : stock::path_join ( root, path ) );
	stock::list < uint8_t > bytes;
	material parent;

	if ( chain.find ( file ) >= 0 || chain.count ( ) >= MATERIAL_PARENTS_MOST ) {

		why = stock::text ( stock::writer ( ).add ( path ).add ( chain.find ( file ) >= 0 ? " is made from itself" : " has too many materials above it" ).get ( ) );

		return false;

	}

	chain.push ( file );

	if ( content::mounting_load ( file, bytes ) != os::file_error::NONE || bytes.count ( ) > MATERIAL_BYTES_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "the material " ).add ( path ).add ( " cannot be read" ).get ( ) );

		return false;

	}

	if ( !material_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), out, why ) ) {

		why = stock::text ( stock::writer ( ).add ( path ).add ( ", " ).add ( why ).get ( ) );

		return false;

	}

	if ( out.from.empty ( ) )
		return true;

	if ( !material_load ( root, out.from, parent, chain, why ) )
		return false;

	for ( int32_t i = 0; i < MATERIAL_FIELDS; i++ )
		if ( !( out.set & 1u << i ) )
			material_field_copy ( parent, i, out );

	if ( out.code.empty ( ) )
		out.code = parent.code;

	for ( const material_knob& one : parent.knobs )
		if ( !material_knob_find ( out, one.name ) )
			out.knobs.push ( one );

	return true;

}