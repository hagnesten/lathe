#include "models/usd/lettering/lettering.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

void models::lettering_line ( lettering& state ) {

	state.out->letter ( '\n' ).repeat ( ' ', state.depth * 4 );

}

void models::lettering_words ( lettering& state, const stock::text& word ) {

	state.out->letter ( '"' );

	for ( int32_t i = 0; i < word.size ( ); i++ ) {

		char one = word [ i ];

		if ( one == '"' || one == '\\' )
			state.out->letter ( '\\' ).letter ( one );
		else if ( one == '\n' )
			state.out->add ( "\\n" );
		else if ( one == '\r' )
			state.out->add ( "\\r" );
		else if ( one == '\t' )
			state.out->add ( "\\t" );
		else
			state.out->letter ( one );

	}

	state.out->letter ( '"' );

}

void models::lettering_file ( lettering& state, const stock::text& file ) {

	const char* mark = file.find ( "@" ) >= 0 ? "@@@" : "@";

	state.out->add ( mark ).add ( file ).add ( mark );

}

void models::lettering_number ( lettering& state, double value, usd_type base ) {

	if ( value != value )
		state.out->add ( "nan" );
	else if ( !stock::is_finite ( value ) )
		state.out->add ( value < 0.0 ? "-inf" : "inf" );
	else if ( base == usd_type::FLOAT || base == usd_type::HALF )
		state.out->real ( static_cast < float > ( value ) );
	else if ( base == usd_type::UCHAR || base == usd_type::INT || base == usd_type::UINT || base == usd_type::INT64 || base == usd_type::UINT64 )
		state.out->number ( stock::to_int64 ( value ) );
	else
		state.out->real ( value );

}

void models::lettering_part ( lettering& state, const usd_value& value, usd_type type, int32_t at ) {

	usd_shape shape = usd_shape_of ( type );
	int32_t side = type == usd_type::MATRIX2 ? 2 : type == usd_type::MATRIX3 ? 3 : type == usd_type::MATRIX4 ? 4 : 0;
	bool turned = type == usd_type::QUATERNION_DOUBLE || type == usd_type::QUATERNION_FLOAT || type == usd_type::QUATERNION_HALF;

	if ( at < value.words.count ( ) ) {

		if ( type == usd_type::ASSET )
			lettering_file ( state, value.words [ at ] );
		else
			lettering_words ( state, value.words [ at ] );

		return;

	}

	if ( shape.width == 1 ) {

		if ( type == usd_type::BOOL )
			state.out->add ( value.numbers [ at ] != 0.0 ? "true" : "false" );
		else
			lettering_number ( state, value.numbers [ at ], shape.base );

		return;

	}

	state.out->add ( side > 0 ? "( " : "(" );

	for ( int32_t i = 0; i < shape.width; i++ ) {

		int32_t from = turned ? ( i + 3 ) % 4 : i;

		if ( side > 0 && i % side == 0 )
			state.out->add ( i == 0 ? "(" : "), (" );
		else if ( i > 0 )
			state.out->add ( ", " );

		lettering_number ( state, value.numbers [ at * shape.width + from ], shape.base );

	}

	state.out->add ( side > 0 ? ") )" : ")" );

}

void models::lettering_value ( lettering& state, const usd_value& value ) {

	usd_shape shape = usd_shape_of ( value.type );
	bool listed = value.array || value.type == usd_type::TOKENS || value.type == usd_type::STRINGS || value.type == usd_type::DOUBLES;
	int32_t count = value.words.empty ( ) ? value.numbers.count ( ) / shape.width : value.words.count ( );

	if ( value.blocked || ( !listed && count == 0 ) ) {

		state.out->add ( "None" );

		return;

	}

	if ( !listed ) {

		lettering_part ( state, value, value.type, 0 );

		return;

	}

	state.out->letter ( '[' );

	for ( int32_t i = 0; i < count; i++ ) {

		if ( i > 0 )
			state.out->add ( ", " );

		lettering_part ( state, value, value.type, i );

	}

	state.out->letter ( ']' );

}

void models::lettering_items ( lettering& state, const char* name, const usd_listing& listing, bool files ) {

	const char* const changes [ USD_ITEMS ] = { "", "add ", "prepend ", "append ", "delete ", "reorder " };

	for ( int32_t k = 0; k < USD_ITEMS; k++ ) {

		const stock::list < usd_item >& items = listing.items [ k ];

		if ( items.empty ( ) && !( k == 0 && listing.whole ) )
			continue;

		lettering_line ( state );
		state.out->add ( changes [ k ] ).add ( name ).add ( " = " );

		bool bracketed = items.count ( ) > 1 || ( !files && !items.empty ( ) );

		if ( items.empty ( ) )
			state.out->add ( "None" );

		if ( bracketed )
			state.out->letter ( '[' );

		for ( int32_t i = 0; i < items.count ( ); i++ ) {

			const usd_item& one = items [ i ];

			if ( i > 0 )
				state.out->add ( ", " );

			if ( !files ) {

				lettering_words ( state, one.path );

				continue;

			}

			if ( !one.asset.empty ( ) )
				lettering_file ( state, one.asset );

			if ( !one.path.empty ( ) || one.asset.empty ( ) )
				state.out->letter ( '<' ).add ( one.path ).letter ( '>' );

			if ( one.offset != 0.0 || one.scale != 1.0 )
				state.out->add ( " (offset = " ).real ( one.offset ).add ( "; scale = " ).real ( one.scale ).letter ( ')' );

		}

		if ( bracketed )
			state.out->letter ( ']' );

	}

}

bool models::lettering_known ( const stock::text& name ) {

	const char* const held [ ] = { "specifier", "typeName", "custom", "variability", "default", "timeSamples", "targetPaths", "connectionPaths", "properties", "subLayers", "subLayerOffsets", "variantSelection", "comment" };

	for ( const char* one : held )
		if ( name == one )
			return true;

	return name.ends ( "Children" ) || name.ends ( "Order" );

}

void models::lettering_layers ( lettering& state, const usd_spec& spec ) {

	const usd_field* named = usd_field_of ( *state.layer, spec, "subLayers" );
	const usd_field* shifted = usd_field_of ( *state.layer, spec, "subLayerOffsets" );
	usd_value names;
	usd_value shifts;

	if ( !named || !usd_value_of ( *state.layer, *named, names ) || names.words.empty ( ) )
		return;

	if ( shifted )
		usd_value_of ( *state.layer, *shifted, shifts );

	lettering_line ( state );
	state.out->add ( "subLayers = [" );
	state.depth++;

	for ( int32_t i = 0; i < names.words.count ( ); i++ ) {

		lettering_line ( state );
		lettering_file ( state, names.words [ i ] );

		if ( i * 2 + 1 < shifts.numbers.count ( ) && ( shifts.numbers [ i * 2 ] != 0.0 || shifts.numbers [ i * 2 + 1 ] != 1.0 ) )
			state.out->add ( " (offset = " ).real ( shifts.numbers [ i * 2 ] ).add ( "; scale = " ).real ( shifts.numbers [ i * 2 + 1 ] ).letter ( ')' );

		if ( i + 1 < names.words.count ( ) )
			state.out->letter ( ',' );

	}

	state.depth--;
	lettering_line ( state );
	state.out->letter ( ']' );

}

void models::lettering_meta ( lettering& state, const usd_spec& spec ) {

	const char* const kept [ LETTERING_LISTS ] = { "references", "payload", "inheritPaths", "specializes", "variantSetNames", "apiSchemas" };
	const char* const written [ LETTERING_LISTS ] = { "references", "payload", "inherits", "specializes", "variantSets", "apiSchemas" };
	const char* const truths [ 3 ] = { "active", "instanceable", "hidden" };
	stock::writer* page = state.out;
	stock::writer inside;

	state.out = &inside;
	state.depth++;
	lettering_layers ( state, spec );

	for ( const usd_field& field : spec.fields ) {

		const stock::text& name = state.layer->tokens [ field.name ];
		usd_listing listing;
		usd_value value;
		bool listed = false;

		if ( name == "variantSelection" && usd_value_of ( *state.layer, field, value ) ) {

			lettering_line ( state );
			inside.add ( "variants = {" );

			for ( int32_t i = 0; i + 1 < value.words.count ( ); i += 2 ) {

				inside.add ( " string " ).add ( value.words [ i ] ).add ( " = " );
				lettering_words ( state, value.words [ i + 1 ] );
				inside.letter ( ';' );

			}

			inside.add ( " }" );

		}

		if ( lettering_known ( name ) )
			continue;

		for ( int32_t i = 0; i < LETTERING_LISTS && !listed; i++ ) {

			if ( !( name == kept [ i ] ) )
				continue;

			listed = true;

			if ( usd_listing_of ( *state.layer, field, listing ) )
				lettering_items ( state, written [ i ], listing, i < 4 );

		}

		if ( listed || !usd_value_of ( *state.layer, field, value ) || ( value.numbers.empty ( ) && value.words.empty ( ) ) )
			continue;

		for ( const char* one : truths )
			if ( name == one )
				value.type = usd_type::BOOL;

		lettering_line ( state );
		inside.add ( name == "documentation" ? stock::text ( "doc" ) : name ).add ( " = " );
		lettering_value ( state, value );

	}

	state.depth--;
	state.out = page;

	if ( inside.empty ( ) )
		return;

	page->add ( state.depth == 0 && spec.form == usd_form::LAYER ? "\n(" : " (" ).add ( inside.get ( ), inside.size ( ) );
	lettering_line ( state );
	page->letter ( ')' );

}

void models::lettering_property ( lettering& state, const stock::text& prim, const stock::text& name ) {

	const usd_layer& layer = *state.layer;
	const usd_spec* spec = usd_spec_at ( layer, stock::writer ( ).add ( prim ).letter ( '.' ).add ( name ).take ( ) );
	bool told = false;

	if ( !spec )
		return;

	bool relation = spec->form == usd_form::RELATION;
	const usd_field* linked = usd_field_of ( layer, *spec, relation ? "targetPaths" : "connectionPaths" );
	const usd_field* rest = usd_field_of ( layer, *spec, "default" );
	const usd_field* moved = usd_field_of ( layer, *spec, "timeSamples" );
	const usd_field* fixed = usd_field_of ( layer, *spec, "variability" );
	stock::text type = relation ? stock::text ( "rel" ) : usd_word ( layer, *spec, "typeName" );
	stock::writer start;
	usd_listing listing;
	usd_value value;

	if ( !relation && fixed && usd_value_of ( layer, *fixed, value ) && value.numbers.count ( ) == 1 && value.numbers [ 0 ] == 1.0 )
		start.add ( "uniform " );

	start.add ( type ).letter ( ' ' ).add ( name );

	if ( linked && usd_listing_of ( layer, *linked, listing ) ) {

		if ( !relation )
			start.add ( ".connect" );

		lettering_items ( state, start.get ( ), listing, true );
		told = true;

	}

	if ( moved ) {

		stock::list < double > times;
		stock::list < usd_field > samples;

		usd_times_of ( layer, *moved, times, samples );
		lettering_line ( state );
		state.out->add ( type ).letter ( ' ' ).add ( name ).add ( ".timeSamples = {" );
		state.depth++;

		for ( int32_t i = 0; i < times.count ( ) && i < samples.count ( ); i++ ) {

			usd_value_of ( layer, samples [ i ], value );
			lettering_line ( state );
			state.out->real ( times [ i ] ).add ( ": " );
			lettering_value ( state, value );
			state.out->letter ( ',' );

		}

		state.depth--;
		lettering_line ( state );
		state.out->letter ( '}' );

	}

	if ( told && !rest )
		return;

	if ( !told && ( rest || !moved ) ) {

		lettering_line ( state );
		state.out->add ( start.get ( ), start.size ( ) );

	}

	if ( !rest || !usd_value_of ( layer, *rest, value ) ) {

		if ( !moved )
			lettering_meta ( state, *spec );

		return;

	}

	if ( told ) {

		lettering_line ( state );
		state.out->add ( type ).letter ( ' ' ).add ( name );

	}

	state.out->add ( " = " );
	lettering_value ( state, value );
	lettering_meta ( state, *spec );

}

void models::lettering_prim ( lettering& state, const stock::text& path, const stock::text& name ) {

	const char* const kinds [ 3 ] = { "def", "over", "class" };
	const usd_spec* spec = usd_spec_at ( *state.layer, path );
	usd_value kind;

	if ( !spec || state.depth > USD_NEST_MOST * 4 )
		return;

	const usd_field* told = usd_field_of ( *state.layer, *spec, "specifier" );
	stock::text type = usd_word ( *state.layer, *spec, "typeName" );
	int32_t which = told && usd_value_of ( *state.layer, *told, kind ) && kind.numbers.count ( ) == 1 ? stock::clamp ( stock::to_int32 ( kind.numbers [ 0 ] ), 0, 2 ) : 1;

	state.out->letter ( '\n' );
	lettering_line ( state );
	state.out->add ( kinds [ which ] ).letter ( ' ' );

	if ( !type.empty ( ) )
		state.out->add ( type ).letter ( ' ' );

	lettering_words ( state, name );
	lettering_meta ( state, *spec );
	lettering_line ( state );
	state.out->letter ( '{' );
	state.depth++;
	lettering_body ( state, path );
	state.depth--;
	lettering_line ( state );
	state.out->letter ( '}' );

}

void models::lettering_body ( lettering& state, const stock::text& path ) {

	const usd_spec* spec = usd_spec_at ( *state.layer, path );
	const stock::list < stock::text >* variants = state.variants.find ( path );
	stock::text open;

	if ( !spec )
		return;

	for ( const stock::text& name : spec->properties )
		lettering_property ( state, path, name );

	for ( const stock::text& name : spec->children )
		lettering_prim ( state, usd_child ( path, name ), name );

	for ( int32_t i = 0; variants && i < variants->count ( ); i++ ) {

		const stock::text& one = ( *variants ) [ i ];
		int32_t from = one.find_last ( '{' ) + 1;
		int32_t middle = one.find ( "=", from );
		stock::text set = one.part ( from, middle - from );
		const usd_spec* held = usd_spec_at ( *state.layer, one );

		if ( !( set == open ) ) {

			if ( !open.empty ( ) ) {

				state.depth--;
				lettering_line ( state );
				state.out->letter ( '}' );

			}

			lettering_line ( state );
			state.out->add ( "variantSet " );
			lettering_words ( state, set );
			state.out->add ( " = {" );
			state.depth++;
			open = set;

		}

		lettering_line ( state );
		lettering_words ( state, one.part ( middle + 1, one.size ( ) - middle - 2 ) );
		lettering_meta ( state, *held );
		state.out->add ( " {" );
		state.depth++;
		lettering_body ( state, one );
		state.depth--;
		lettering_line ( state );
		state.out->letter ( '}' );

	}

	if ( open.empty ( ) )
		return;

	state.depth--;
	lettering_line ( state );
	state.out->letter ( '}' );

}

void models::letters_write ( const usd_layer& layer, stock::writer& out ) {

	lettering state;
	const usd_spec* top = usd_spec_at ( layer, stock::text ( "/" ) );

	state.layer = &layer;
	state.out = &out;
	out.add ( "#usda 1.0" );

	if ( !top )
		return;

	for ( const stock::text& path : layer.places.keys ) {

		if ( !path.ends ( "}" ) || path.ends ( "=}" ) || path.find ( "=" ) < 0 )
			continue;

		state.variants.at_or_add ( path.part ( 0, path.find_last ( '{' ) ) ).push ( path );

	}

	lettering_meta ( state, *top );
	lettering_body ( state, stock::text ( "/" ) );
	out.letter ( '\n' );

}