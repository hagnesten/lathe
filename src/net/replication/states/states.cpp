#include "net/replication/states/states.h"
#include "net/replication/parentage/parentage.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

uint32_t net::ids_net ( const id_map& ids, world::entity which ) {

	const uint32_t* found = ids.to_net.find ( world::entity_bits ( which ) );

	return found ? *found : 0;

}

world::entity net::ids_local ( const id_map& ids, uint32_t net ) {

	const uint64_t* found = net != 0 ? ids.to_local.find ( net ) : nullptr;

	return found ? world::entity_from_bits ( *found ) : world::entity ( );

}

void net::ids_set ( id_map& ids, world::entity which, uint32_t net ) {

	ids.to_net.set ( world::entity_bits ( which ), net );
	ids.to_local.set ( net, world::entity_bits ( which ) );

}

void net::ids_drop ( id_map& ids, uint32_t net ) {

	const uint64_t* found = ids.to_local.find ( net );

	if ( found ) {

		ids.to_net.remove ( *found );
		ids.to_local.remove ( net );

	}

}

void net::ids_miss ( const id_map& ids, const unmet_link& one, stock::list < unmet_link >& unmet ) {

	if ( one.net != 0 && !ids.to_local.find ( one.net ) && unmet.count ( ) < STATES_UNMET_MOST )
		unmet.push ( one );

}

void net::state_read ( const world::world& in, const net_catalog& catalog, world::entity which, const id_map& ids, entity_state& out ) {

	out.types.clear ( );
	out.values.clear ( );
	out.link = parentage_read ( in, which, ids );

	const world::entity_slot* slot = world::entities_slot ( in.entities, which );

	if ( !slot )
		return;

	const world::table& rows = in.tables [ slot->table ];

	for ( int32_t c = 0; c < rows.columns.count ( ); c++ ) {

		int32_t at = catalog_of ( catalog, rows.columns [ c ].type );

		if ( at == CATALOG_NONE )
			continue;

		out.types.push ( static_cast < uint16_t > ( at ) );

	}

	for ( int32_t i = 1; i < out.types.count ( ); i++ )
		for ( int32_t j = i; j > 0 && out.types [ j - 1 ] > out.types [ j ]; j-- )
			stock::swap ( out.types [ j - 1 ], out.types [ j ] );

	for ( uint16_t at : out.types ) {

		const net_type& type = catalog.types [ at ];
		int32_t column = world::table_column_of ( rows, type.type );
		const uint8_t* cell = rows.columns [ column ].size > 0 ? world::table_cell ( rows, slot->chunk, slot->row, column ) : nullptr;

		for ( const net_field& field : type.fields )
			out.values.push ( cell ? state_value_read ( cell, field, ids ) : 0 );

	}

}

bool net::state_same ( const entity_state& a, const entity_state& b ) {

	if ( a.types.count ( ) != b.types.count ( ) || a.values.count ( ) != b.values.count ( ) || !figures_same ( a.acting, b.acting ) || !parentage_same ( a.link, b.link ) )
		return false;

	for ( int32_t i = 0; i < a.types.count ( ); i++ )
		if ( a.types [ i ] != b.types [ i ] )
			return false;

	return a.values.empty ( ) || stock::bytes_equal ( a.values.data ( ), b.values.data ( ), static_cast < int64_t > ( a.values.count ( ) ) * 8 );

}

bool net::state_same_parts ( const entity_state& a, const entity_state& b ) {

	if ( a.types.count ( ) != b.types.count ( ) || a.values.count ( ) != b.values.count ( ) )
		return false;

	for ( int32_t i = 0; i < a.types.count ( ); i++ )
		if ( a.types [ i ] != b.types [ i ] )
			return false;

	return true;

}

bool net::state_close ( const net_catalog& catalog, const entity_state& a, const entity_state& b, double close ) {

	int32_t value = 0;

	if ( !state_same_parts ( a, b ) || !parentage_same ( a.link, b.link ) )
		return false;

	for ( uint16_t at : a.types ) {

		for ( const net_field& field : catalog.types [ at ].fields ) {

			if ( !state_value_close ( field, a.values [ value ], b.values [ value ], close ) )
				return false;

			value++;

		}

	}

	return true;

}

bool net::state_value_close ( const net_field& field, int64_t a, int64_t b, double close ) {

	if ( a == b )
		return true;

	if ( field.codec == net_codec::QUANTIZED ) {

		double quanta = field.step > 0.0 ? close / field.step : 0.0;

		return stock::abs ( static_cast < double > ( a - b ) ) <= stock::max ( quanta, 2.0 );

	}

	if ( field.codec == net_codec::RAW32 || field.codec == net_codec::RAW64 ) {

		double p = state_value_real ( field, a );

		return stock::abs ( p - state_value_real ( field, b ) ) <= close * stock::max ( 1.0, stock::abs ( p ) );

	}

	return field.codec == net_codec::ROTATION && state_rotation_alike ( a, b ) >= 1.0 - close * close;

}

double net::state_value_real ( const net_field& field, int64_t value ) {

	double real = static_cast < double > ( value ) * field.step;

	if ( field.codec == net_codec::RAW64 )
		stock::bytes_copy ( &real, &value, 8 );

	if ( field.codec == net_codec::RAW32 ) {

		float single = 0.0f;
		uint32_t bits = static_cast < uint32_t > ( value );

		stock::bytes_copy ( &single, &bits, 4 );
		real = static_cast < double > ( single );

	}

	return real;

}

double net::state_rotation_alike ( int64_t a, int64_t b ) {

	float p [ 4 ] = { };
	float q [ 4 ] = { };
	double dot = 0.0;

	state_rotation_unpack ( a, p );
	state_rotation_unpack ( b, q );

	for ( int32_t i = 0; i < 4; i++ )
		dot += static_cast < double > ( p [ i ] ) * static_cast < double > ( q [ i ] );

	return stock::abs ( dot );

}

int32_t net::state_values_of ( const net_catalog& catalog, const entity_state& state, int32_t type_at ) {

	int32_t from = 0;

	for ( uint16_t at : state.types ) {

		if ( at == type_at )
			return from;

		from += catalog.types [ at ].fields.count ( );

	}

	return -1;

}

void net::state_write ( world::world& in, const net_catalog& catalog, world::entity which, const entity_state& state, const id_map& ids, stock::list < unmet_link >* unmet ) {

	if ( !world::entities_alive ( in.entities, which ) )
		return;

	parentage_write ( in, which, state.link, ids );

	for ( const net_type& type : catalog.types )
		if ( world::world_has ( in, which, type.type ) && state_values_of ( catalog, state, static_cast < int32_t > ( &type - catalog.types.data ( ) ) ) < 0 )
			world::world_remove ( in, which, type.type );

	int32_t value = 0;

	for ( uint16_t at : state.types ) {

		const net_type& type = catalog.types [ at ];
		uint8_t* cell = world::world_has ( in, which, type.type ) ? world::world_write ( in, which, type.type ) : world::world_add ( in, which, type.type );

		for ( const net_field& field : type.fields ) {

			if ( cell && value < state.values.count ( ) )
				state_value_write ( cell, field, state.values [ value ], ids );

			if ( unmet && field.codec == net_codec::ENTITY && cell && value < state.values.count ( ) )
				ids_miss ( ids, { which, type.type, field.offset, static_cast < uint32_t > ( state.values [ value ] ) }, *unmet );

			value++;

		}

	}

}

int64_t net::state_value_read ( const uint8_t* cell, const net_field& field, const id_map& ids ) {

	const uint8_t* at = cell + field.offset;

	switch ( field.codec ) {

		case net_codec::BOOLEAN:
			return at [ 0 ] != 0 ? 1 : 0;

		case net_codec::INTEGER: {

			if ( field.size == 1 )
				return field.is_signed ? static_cast < int64_t > ( static_cast < int8_t > ( at [ 0 ] ) ) : static_cast < int64_t > ( at [ 0 ] );

			if ( field.size == 2 ) {

				uint16_t raw = 0;

				stock::bytes_copy ( &raw, at, 2 );

				return field.is_signed ? static_cast < int64_t > ( static_cast < int16_t > ( raw ) ) : static_cast < int64_t > ( raw );

			}

			if ( field.size == 4 ) {

				uint32_t raw = 0;

				stock::bytes_copy ( &raw, at, 4 );

				return field.is_signed ? static_cast < int64_t > ( static_cast < int32_t > ( raw ) ) : static_cast < int64_t > ( raw );

			}

			int64_t raw = 0;

			stock::bytes_copy ( &raw, at, 8 );

			return raw;

		}

		case net_codec::QUANTIZED: {

			if ( field.size == 4 ) {

				float value = 0.0f;

				stock::bytes_copy ( &value, at, 4 );

				return state_quantize ( static_cast < double > ( value ), field.step );

			}

			double value = 0.0;

			stock::bytes_copy ( &value, at, 8 );

			return state_quantize ( value, field.step );

		}

		case net_codec::RAW32: {

			uint32_t raw = 0;

			stock::bytes_copy ( &raw, at, 4 );

			return static_cast < int64_t > ( raw );

		}

		case net_codec::RAW64: {

			int64_t raw = 0;

			stock::bytes_copy ( &raw, at, 8 );

			return raw;

		}

		case net_codec::ENTITY: {

			world::entity link;

			stock::bytes_copy ( &link, at, 8 );

			return link.valid ( ) ? static_cast < int64_t > ( ids_net ( ids, link ) ) : 0;

		}

		case net_codec::ROTATION: {

			float q [ 4 ] = { };

			stock::bytes_copy ( q, at, 16 );

			return state_rotation_pack ( q );

		}

	}

	return 0;

}

void net::state_value_write ( uint8_t* cell, const net_field& field, int64_t value, const id_map& ids ) {

	uint8_t* at = cell + field.offset;

	switch ( field.codec ) {

		case net_codec::BOOLEAN:
			at [ 0 ] = value != 0 ? 1 : 0;
			return;

		case net_codec::INTEGER:
		case net_codec::RAW32:
		case net_codec::RAW64:
			stock::bytes_copy ( at, &value, field.size == 1 || field.size == 2 || field.size == 4 || field.size == 8 ? field.size : 4 );
			return;

		case net_codec::QUANTIZED: {

			double real = static_cast < double > ( value ) * field.step;

			if ( field.size == 4 ) {

				float narrow = static_cast < float > ( real );

				stock::bytes_copy ( at, &narrow, 4 );

				return;

			}

			stock::bytes_copy ( at, &real, 8 );

			return;

		}

		case net_codec::ENTITY: {

			world::entity link = ids_local ( ids, static_cast < uint32_t > ( value ) );

			stock::bytes_copy ( at, &link, 8 );

			return;

		}

		case net_codec::ROTATION: {

			float q [ 4 ] = { };

			state_rotation_unpack ( value, q );
			stock::bytes_copy ( at, q, 16 );

			return;

		}

	}

}

int64_t net::state_rotation_pack ( const float* q ) {

	int32_t largest = 0;
	float most = -1.0f;

	for ( int32_t i = 0; i < 4; i++ ) {

		float size = q [ i ] < 0.0f ? -q [ i ] : q [ i ];

		if ( size > most ) {

			most = size;
			largest = i;

		}

	}

	float sign = q [ largest ] < 0.0f ? -1.0f : 1.0f;
	uint64_t packed = static_cast < uint64_t > ( largest );
	int32_t shift = 2;

	for ( int32_t i = 0; i < 4; i++ ) {

		if ( i == largest )
			continue;

		double part = static_cast < double > ( q [ i ] * sign ) * stock::sqrt_two;
		double scaled = ( part * 0.5 + 0.5 ) * STATES_ROTATION_SCALE;

		if ( !( scaled >= 0.0 ) )
			scaled = 0.0;

		if ( scaled > STATES_ROTATION_SCALE )
			scaled = STATES_ROTATION_SCALE;

		packed |= static_cast < uint64_t > ( stock::round_to_int64 ( scaled ) ) << shift;
		shift += CATALOG_ROTATION_BITS;

	}

	return static_cast < int64_t > ( packed );

}

void net::state_rotation_unpack ( int64_t packed, float* q ) {

	uint64_t bits = static_cast < uint64_t > ( packed );
	int32_t largest = static_cast < int32_t > ( bits & 3 );
	int32_t shift = 2;
	double sum = 0.0;
	double parts [ 4 ] = { };

	for ( int32_t i = 0; i < 4; i++ ) {

		if ( i == largest )
			continue;

		double scaled = static_cast < double > ( ( bits >> shift ) & ( ( 1ull << CATALOG_ROTATION_BITS ) - 1 ) );

		parts [ i ] = ( scaled / STATES_ROTATION_SCALE - 0.5 ) * 2.0 / stock::sqrt_two;
		sum += parts [ i ] * parts [ i ];
		shift += CATALOG_ROTATION_BITS;

	}

	parts [ largest ] = sum < 1.0 ? stock::sqrt ( 1.0 - sum ) : 0.0;

	for ( int32_t i = 0; i < 4; i++ )
		q [ i ] = static_cast < float > ( parts [ i ] );

}

int64_t net::state_quantize ( double value, double step ) {

	if ( !( step > 0.0 ) || !( value == value ) )
		return 0;

	double scaled = value / step;

	if ( scaled > STATES_QUANTA_MOST )
		scaled = STATES_QUANTA_MOST;

	if ( scaled < -STATES_QUANTA_MOST )
		scaled = -STATES_QUANTA_MOST;

	return stock::round_to_int64 ( scaled );

}

void net::state_encode ( stock::pack_writer& out, const net_catalog& catalog, const entity_state& now, const entity_state* base ) {

	bool same = base && base->types.count ( ) == now.types.count ( ) && base->values.count ( ) == now.values.count ( );

	for ( int32_t i = 0; same && i < now.types.count ( ); i++ )
		same = base->types [ i ] == now.types [ i ];

	out.flag ( same );

	if ( !same ) {

		out.varint ( static_cast < uint64_t > ( now.types.count ( ) ) );

		uint16_t previous = 0;

		for ( uint16_t at : now.types ) {

			out.varint ( static_cast < uint64_t > ( at - previous ) );
			previous = at;

		}

	}

	int32_t value = 0;

	for ( uint16_t at : now.types ) {

		for ( const net_field& field : catalog.types [ at ].fields ) {

			int64_t current = now.values [ value ];

			if ( same ) {

				int64_t old = base->values [ value ];

				out.flag ( current != old );

				if ( current != old )
					state_put_value ( out, field, current, &old );

			} else {

				state_put_value ( out, field, current, nullptr );

			}

			value++;

		}

	}

	bool moved = !parentage_same ( now.link, base ? base->link : entity_link ( ) );

	figures_write ( now.acting, base ? &base->acting : nullptr, out );
	out.flag ( moved );

	if ( moved )
		parentage_put ( now.link, out );

}

bool net::state_decode ( stock::pack_reader& in, const net_catalog& catalog, const entity_state* base, entity_state& out ) {

	out.types.clear ( );
	out.values.clear ( );

	bool same = in.flag ( );

	if ( same && !base ) {

		in.failed = true;

		return false;

	}

	if ( same ) {

		out.types = base->types;

	} else {

		uint64_t count = in.varint ( );
		uint64_t previous = 0;

		if ( count > STATES_TYPES_MOST ) {

			in.failed = true;

			return false;

		}

		for ( uint64_t i = 0; i < count; i++ ) {

			uint64_t at = previous + in.varint ( );

			if ( in.failed || at >= static_cast < uint64_t > ( catalog.types.count ( ) ) || ( i > 0 && at <= previous ) ) {

				in.failed = true;

				return false;

			}

			out.types.push ( static_cast < uint16_t > ( at ) );
			previous = at;

		}

	}

	int32_t value = 0;

	for ( uint16_t at : out.types ) {

		for ( const net_field& field : catalog.types [ at ].fields ) {

			if ( same ) {

				if ( value >= base->values.count ( ) ) {

					in.failed = true;

					return false;

				}

				int64_t old = base->values [ value ];

				out.values.push ( in.flag ( ) ? state_take_value ( in, field, &old ) : old );

			} else {

				out.values.push ( state_take_value ( in, field, nullptr ) );

			}

			value++;

			if ( in.failed || value > STATES_VALUES_MOST )
				return false;

		}

	}

	if ( same && value != base->values.count ( ) ) {

		in.failed = true;

		return false;

	}

	if ( !figures_read ( in, base ? &base->acting : nullptr, out.acting ) )
		return false;

	out.link = base ? base->link : entity_link ( );

	if ( in.flag ( ) && !parentage_take ( in, out.link ) )
		in.failed = true;

	return !in.failed;

}

void net::state_put_value ( stock::pack_writer& out, const net_field& field, int64_t value, const int64_t* old ) {

	switch ( field.codec ) {

		case net_codec::BOOLEAN:
			if ( !old )
				out.flag ( value != 0 );
			return;

		case net_codec::INTEGER:
		case net_codec::QUANTIZED:
		case net_codec::ENTITY:
			out.signed_varint ( static_cast < int64_t > ( static_cast < uint64_t > ( value ) - static_cast < uint64_t > ( old ? *old : 0 ) ) );
			return;

		case net_codec::RAW32:
			out.u32 ( static_cast < uint32_t > ( value ) );
			return;

		case net_codec::RAW64:
			out.u64 ( static_cast < uint64_t > ( value ) );
			return;

		case net_codec::ROTATION:
			out.bits ( static_cast < uint32_t > ( value ), 32 );
			out.bits ( static_cast < uint32_t > ( static_cast < uint64_t > ( value ) >> 32 ), 2 + CATALOG_ROTATION_BITS * 3 - 32 );
			return;

	}

}

int64_t net::state_take_value ( stock::pack_reader& in, const net_field& field, const int64_t* old ) {

	switch ( field.codec ) {

		case net_codec::BOOLEAN:
			return old ? ( *old != 0 ? 0 : 1 ) : ( in.flag ( ) ? 1 : 0 );

		case net_codec::INTEGER:
		case net_codec::QUANTIZED:
		case net_codec::ENTITY:
			return static_cast < int64_t > ( static_cast < uint64_t > ( in.signed_varint ( ) ) + static_cast < uint64_t > ( old ? *old : 0 ) );

		case net_codec::RAW32:
			return static_cast < int64_t > ( in.u32 ( ) );

		case net_codec::RAW64:
			return static_cast < int64_t > ( in.u64 ( ) );

		case net_codec::ROTATION: {

			uint64_t low = in.bits ( 32 );
			uint64_t high = in.bits ( 2 + CATALOG_ROTATION_BITS * 3 - 32 );

			return static_cast < int64_t > ( low | ( high << 32 ) );

		}

	}

	return 0;

}