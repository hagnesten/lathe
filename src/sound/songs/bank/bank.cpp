#include "sound/songs/bank/bank.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

sound::bank_rule sound::bank_rule_of ( int32_t value ) {

	switch ( static_cast < bank_value > ( value ) ) {

		case bank_value::CUT:

			return { 13500, true };

		case bank_value::SHAKE_DELAY:
		case bank_value::WAVER_DELAY:
		case bank_value::SWEEP_DELAY:
		case bank_value::SWEEP_ATTACK:
		case bank_value::SWEEP_HOLD:
		case bank_value::SWEEP_DECAY:
		case bank_value::SWEEP_RELEASE:
		case bank_value::LEVEL_DELAY:
		case bank_value::LEVEL_ATTACK:
		case bank_value::LEVEL_HOLD:
		case bank_value::LEVEL_DECAY:
		case bank_value::LEVEL_RELEASE:

			return { -12000, true };

		case bank_value::SCALE:

			return { 100, true };

		case bank_value::START:
		case bank_value::END:
		case bank_value::LOOP_START:
		case bank_value::LOOP_END:
		case bank_value::START_FAR:
		case bank_value::END_FAR:
		case bank_value::LOOP_START_FAR:
		case bank_value::LOOP_END_FAR:
		case bank_value::MODES:
		case bank_value::CHOKES:

			return { 0, false };

		case bank_value::KEYS:
		case bank_value::FORCES:

			return { 0x7f00, false };

		case bank_value::KEY:
		case bank_value::FORCE:
		case bank_value::ROOT:

			return { -1, false };

		default:

			return { 0, true };

	}

}

bool sound::bank_read ( stock::list < uint8_t >& bytes, instrument_bank& out, stock::text& why ) {

	bank_table tables [ BANK_TABLES ];

	out = instrument_bank ( );
	out.bytes = stock::move ( bytes );

	if ( !bank_tables ( out, tables, why ) )
		return false;

	why = stock::text ( "the sound bank is damaged" );

	for ( int32_t row = 0; row + 1 < tables [ 0 ].rows; row++ )
		if ( !bank_preset_read ( out, tables, row ) )
			return false;

	if ( !out.presets.empty ( ) )
		return true;

	why = stock::text ( "the sound bank has no instruments" );

	return false;

}

bool sound::bank_tables ( instrument_bank& bank, bank_table* tables, stock::text& why ) {

	const char* names [ BANK_TABLES ] = { "phdr", "pbag", "pmod", "pgen", "inst", "ibag", "imod", "igen", "shdr" };
	const int32_t strides [ BANK_TABLES ] = { 38, 4, 10, 4, 22, 4, 10, 4, 46 };
	const uint8_t* bytes = bank.bytes.data ( );
	int64_t size = bank.bytes.count ( );

	if ( size < 12 || stock::bytes_compare ( bytes, "RIFF", 4 ) != 0 || stock::bytes_compare ( bytes + 8, "sfbk", 4 ) != 0 ) {

		why = stock::text ( "it is not a sound bank of instruments (.sf2)" );

		return false;

	}

	for ( int64_t at = 12; at + 8 <= size; ) {

		int64_t length = stock::read_le32 ( bytes + at + 4 );
		bool list = stock::bytes_compare ( bytes + at, "LIST", 4 ) == 0;

		if ( list ) {

			at += 12;

			continue;

		}

		length = stock::min ( length, size - at - 8 );

		if ( stock::bytes_compare ( bytes + at, "smpl", 4 ) == 0 ) {

			bank.samples = bytes + at + 8;
			bank.sample_count = length / 2;

		}

		for ( int32_t t = 0; t < BANK_TABLES; t++ )
			if ( stock::bytes_compare ( bytes + at, names [ t ], 4 ) == 0 )
				tables [ t ] = { bytes + at + 8, length, strides [ t ], static_cast < int32_t > ( length / strides [ t ] ) };

		at += 8 + length + ( length & 1 );

	}

	why = stock::text ( "the sound bank is missing a part" );

	for ( int32_t t = 0; t < BANK_TABLES; t++ )
		if ( !tables [ t ].bytes && t != 2 && t != 6 )
			return false;

	return bank.samples != nullptr;

}

bool sound::bank_zone_read ( const bank_table& bags, const bank_table& values, int32_t bag, bank_zone& zone ) {

	if ( bag + 1 >= bags.rows )
		return false;

	int32_t first = stock::read_le16 ( bags.bytes + bag * 4 );
	int32_t last = stock::read_le16 ( bags.bytes + ( bag + 1 ) * 4 );

	if ( last < first || last > values.rows )
		return false;

	for ( int32_t i = first; i < last; i++ ) {

		int32_t which = stock::read_le16 ( values.bytes + i * 4 );
		uint16_t raw = stock::read_le16 ( values.bytes + i * 4 + 2 );
		bool plain = which == static_cast < int32_t > ( bank_value::KEYS ) || which == static_cast < int32_t > ( bank_value::FORCES ) || which == static_cast < int32_t > ( bank_value::INSTRUMENT ) || which == static_cast < int32_t > ( bank_value::SAMPLE );

		if ( which >= BANK_VALUES )
			continue;

		zone.values [ which ] = plain ? raw : static_cast < int16_t > ( raw );
		zone.given [ which ] = true;

	}

	return true;

}

bool sound::bank_preset_read ( instrument_bank& bank, const bank_table* tables, int32_t row ) {

	const uint8_t* head = tables [ 0 ].bytes + row * 38;
	int32_t letters = 0;
	bank_preset made;
	bank_zone whole;

	while ( letters < 20 && head [ letters ] )
		letters++;

	made.name = stock::text ( reinterpret_cast < const char* > ( head ), letters );
	made.program = stock::read_le16 ( head + 20 );
	made.bank = stock::read_le16 ( head + 22 );
	made.first = bank.regions.count ( );

	int32_t first = stock::read_le16 ( head + 24 );
	int32_t last = stock::read_le16 ( head + 38 + 24 );

	for ( int32_t bag = first; bag < last; bag++ ) {

		bank_zone zone = whole;
		bank_zone inner;

		if ( !bank_zone_read ( tables [ 1 ], tables [ 3 ], bag, zone ) )
			return false;

		if ( !zone.given [ static_cast < int32_t > ( bank_value::INSTRUMENT ) ] ) {

			if ( bag == first )
				whole = zone;

			continue;

		}

		int32_t instrument = zone.values [ static_cast < int32_t > ( bank_value::INSTRUMENT ) ];

		if ( instrument + 1 >= tables [ 4 ].rows )
			return false;

		int32_t from = stock::read_le16 ( tables [ 4 ].bytes + instrument * 22 + 20 );
		int32_t to = stock::read_le16 ( tables [ 4 ].bytes + ( instrument + 1 ) * 22 + 20 );

		for ( int32_t each = from; each < to; each++ ) {

			bank_zone below = inner;

			if ( !bank_zone_read ( tables [ 5 ], tables [ 7 ], each, below ) )
				return false;

			if ( below.given [ static_cast < int32_t > ( bank_value::SAMPLE ) ] ) {

				if ( !bank_join ( bank, tables, zone, below ) )
					return false;

			} else if ( each == from ) {

				inner = below;

			}

		}

	}

	made.count = bank.regions.count ( ) - made.first;

	if ( made.count > 0 )
		bank.presets.push ( stock::move ( made ) );

	return true;

}

bool sound::bank_join ( instrument_bank& bank, const bank_table* tables, const bank_zone& above, const bank_zone& below ) {

	bank_region made;
	int32_t sample = below.values [ static_cast < int32_t > ( bank_value::SAMPLE ) ];

	if ( sample + 1 >= tables [ 8 ].rows || bank.regions.count ( ) >= BANK_REGIONS_MOST )
		return false;

	const uint8_t* head = tables [ 8 ].bytes + sample * 46;

	for ( int32_t v = 0; v < BANK_VALUES; v++ ) {

		bank_rule rule = bank_rule_of ( v );

		made.values [ v ] = ( below.given [ v ] ? below.values [ v ] : rule.usual ) + ( rule.adds && above.given [ v ] ? above.values [ v ] : 0 );

	}

	for ( int32_t side = 0; side < 2; side++ ) {

		int32_t which = static_cast < int32_t > ( side == 0 ? bank_value::KEYS : bank_value::FORCES );
		uint8_t* range = side == 0 ? made.keys : made.forces;
		int32_t outer = above.given [ which ] ? above.values [ which ] : 0x7f00;

		range [ 0 ] = static_cast < uint8_t > ( stock::max ( outer & 0xff, made.values [ which ] & 0xff ) );
		range [ 1 ] = static_cast < uint8_t > ( stock::min ( outer >> 8, made.values [ which ] >> 8 ) );

	}

	const bank_value nears [ 4 ] = { bank_value::START, bank_value::END, bank_value::LOOP_START, bank_value::LOOP_END };
	const bank_value fars [ 4 ] = { bank_value::START_FAR, bank_value::END_FAR, bank_value::LOOP_START_FAR, bank_value::LOOP_END_FAR };
	int32_t* places [ 4 ] = { &made.start, &made.end, &made.loop_start, &made.loop_end };

	for ( int32_t i = 0; i < 4; i++ ) {

		int64_t place = static_cast < int64_t > ( stock::read_le32 ( head + 20 + i * 4 ) ) + made.values [ static_cast < int32_t > ( nears [ i ] ) ] + made.values [ static_cast < int32_t > ( fars [ i ] ) ] * 32768ll;

		*places [ i ] = static_cast < int32_t > ( stock::max ( stock::min ( place, bank.sample_count ), static_cast < int64_t > ( 0 ) ) );

	}

	int32_t type = stock::read_le16 ( head + 44 );
	int32_t root = made.values [ static_cast < int32_t > ( bank_value::ROOT ) ];

	made.rate = static_cast < int32_t > ( stock::min ( stock::read_le32 ( head + 36 ), 768000u ) );
	made.root = root >= 0 && root <= 127 ? root : head [ 40 ] <= 127 ? head [ 40 ] : 60;
	made.tuned = static_cast < int8_t > ( head [ 41 ] );

	if ( made.loop_start < made.start || made.loop_end > made.end || made.loop_end - made.loop_start < 2 )
		made.values [ static_cast < int32_t > ( bank_value::MODES ) ] = 0;

	if ( made.keys [ 0 ] > made.keys [ 1 ] || made.forces [ 0 ] > made.forces [ 1 ] || made.end - made.start < 2 || made.rate == 0 || ( type & 0x8000 ) )
		return true;

	bank.regions.push ( made );

	return true;

}

const sound::bank_preset* sound::bank_find ( const instrument_bank& bank, int32_t number, int32_t program ) {

	const int32_t tries [ 3 ] [ 2 ] = { { number, program }, { number == BANK_DRUMS ? BANK_DRUMS : 0, program }, { number == BANK_DRUMS ? BANK_DRUMS : 0, 0 } };

	for ( const auto& each : tries )
		for ( const bank_preset& one : bank.presets )
			if ( one.bank == each [ 0 ] && one.program == each [ 1 ] )
				return &one;

	return number == BANK_DRUMS ? nullptr : &bank.presets [ 0 ];

}