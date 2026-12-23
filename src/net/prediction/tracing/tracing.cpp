#include "net/prediction/tracing/tracing.h"
#include "net/replication/parentage/parentage.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"

void net::tracing_add ( guess_trace& of, const net_catalog& catalog, int64_t tick, const entity_state* guessed, const entity_state& told, bool acts_alike, double close ) {

	traced_tick made;
	bool same = guessed && state_same_parts ( *guessed, told );
	int32_t value = 0;

	if ( !of.on )
		return;

	made.tick = tick;
	made.ruling = !guessed ? trace_ruling::NOT_GUESSED : !same ? trace_ruling::OTHER_PARTS : !parentage_same ( guessed->link, told.link ) ? trace_ruling::OTHER_PARENT : acts_alike ? trace_ruling::RIGHT : trace_ruling::OTHER_ACTION;

	for ( int32_t t = 0; same && t < told.types.count ( ); t++ ) {

		const net_type& type = catalog.types [ told.types [ t ] ];

		for ( int32_t f = 0; f < type.fields.count ( ); f++, value++ ) {

			int64_t mine = guessed->values [ value ];
			int64_t theirs = told.values [ value ];

			if ( mine == theirs )
				continue;

			bool near = state_value_close ( type.fields [ f ], mine, theirs, close );

			made.fields.push ( { told.types [ t ], static_cast < uint16_t > ( f ), mine, theirs, near } );

			if ( !near )
				made.ruling = trace_ruling::WRONG;

		}

	}

	if ( of.kept.count ( ) >= TRACING_KEPT )
		of.kept.remove ( 0 );

	of.kept.push ( stock::move ( made ) );

}

const net::traced_tick* net::tracing_at ( const guess_trace& of, int64_t tick ) {

	for ( const traced_tick& one : of.kept )
		if ( one.tick == tick )
			return &one;

	return nullptr;

}

const net::traced_field* net::tracing_worst ( const net_catalog& catalog, const traced_tick& of ) {

	const traced_field* worst = nullptr;
	double most = -1.0;

	for ( const traced_field& one : of.fields ) {

		double apart = stock::abs ( tracing_apart ( catalog.types [ one.type ].fields [ one.field ], one.guessed, one.told ) );

		if ( ( worst && one.close && !worst->close ) || ( worst && one.close == worst->close && apart <= most ) )
			continue;

		worst = &one;
		most = apart;

	}

	return worst;

}

double net::tracing_apart ( const net_field& field, int64_t a, int64_t b ) {

	if ( field.codec == net_codec::QUANTIZED )
		return static_cast < double > ( a - b ) * field.step;

	if ( field.codec == net_codec::RAW32 || field.codec == net_codec::RAW64 )
		return state_value_real ( field, a ) - state_value_real ( field, b );

	if ( field.codec == net_codec::ROTATION )
		return 2.0 * stock::degrees_per_radian * stock::acos ( stock::min ( state_rotation_alike ( a, b ), 1.0 ) );

	if ( field.codec == net_codec::INTEGER )
		return static_cast < double > ( a ) - static_cast < double > ( b );

	return 1.0;

}

void net::tracing_name ( const world::type_registry& types, const net_type& in, int32_t field, stock::writer& out ) {

	const char* name = in.name.get ( );
	int32_t from = 0;

	for ( int32_t i = 0; i + 1 < in.name.size ( ); i++ )
		if ( name [ i ] == ':' && name [ i + 1 ] == ':' )
			from = i + 2;

	out.add ( name + from ).letter ( '.' );
	tracing_path ( types, types.types [ in.type ], in.fields [ field ].offset, out );

}

void net::tracing_path ( const world::type_registry& types, const world::type_record& record, int32_t offset, stock::writer& out ) {

	for ( const world::field_record& field : record.fields ) {

		const world::type_record* nested = field.kind == world::field_kind::RECORD ? world::types_at ( types, field.record ) : nullptr;
		int32_t width = nested ? nested->size : world::field_size ( field.kind );

		if ( width <= 0 || offset < field.offset || offset >= field.offset + width * field.count )
			continue;

		int32_t at = ( offset - field.offset ) / width;

		out.add ( field.name );

		if ( field.count > 1 )
			out.letter ( '[' ).number ( at ).letter ( ']' );

		if ( !nested || field.record == types.quaternion )
			return;

		out.letter ( '.' );
		tracing_path ( types, *nested, offset - field.offset - at * width, out );

		return;

	}

}

void net::tracing_value ( const net_field& field, int64_t value, stock::writer& out ) {

	float turned [ 4 ] = { };

	switch ( field.codec ) {

		case net_codec::BOOLEAN:
			out.add ( value ? "true" : "false" );
			break;

		case net_codec::ENTITY:
			out.add ( value ? "entity " : "no entity" );

			if ( value )
				out.number ( value );

			break;

		case net_codec::QUANTIZED:
		case net_codec::RAW32:
		case net_codec::RAW64:
			out.fixed ( state_value_real ( field, value ), 3 );
			break;

		case net_codec::ROTATION:
			state_rotation_unpack ( value, turned );

			for ( int32_t i = 0; i < 4; i++ )
				out.add ( i > 0 ? " " : "" ).fixed ( static_cast < double > ( turned [ i ] ), 3 );

			break;

		case net_codec::INTEGER:
			out.number ( value );
			break;

	}

}