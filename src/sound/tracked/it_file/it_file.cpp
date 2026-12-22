#include "sound/tracked/it_file/it_file.h"
#include "sound/tracked/letters/letters.h"
#include "stock/math/scalar/scalar.h"

uint32_t sound::it_bits::take ( int32_t count ) {

	uint32_t made = 0;

	for ( int32_t i = 0; i < count; i++, at++ )
		if ( at < size * 8 && ( from [ at >> 3 ] >> ( at & 7 ) & 1 ) != 0 )
			made |= 1u << i;

	return made;

}

bool sound::it_bits::over ( ) const {

	return at > size * 8;

}

bool sound::it_file_read ( const tracked_bytes& from, tracked_song& out, stock::text& why ) {

	int32_t orders = from.little ( 32 );
	int32_t instruments = from.little ( 34 );
	int32_t samples = from.little ( 36 );
	int32_t patterns = from.little ( 38 );
	int32_t flags = from.little ( 44 );
	int64_t lists = 192 + static_cast < int64_t > ( orders );

	out.kind = tracked_kind::IT;
	out.name = from.words ( 4, 26 );
	out.channels = TRACKED_CHANNELS_MOST;
	out.even = ( flags & 8 ) != 0;
	out.old_effects = ( flags & 16 ) != 0;
	out.linked = ( flags & 32 ) != 0;
	out.volume = stock::min ( static_cast < int32_t > ( from.byte ( 48 ) ), 128 );
	out.level = static_cast < float > ( stock::clamp ( static_cast < int32_t > ( from.byte ( 49 ) ), 16, 128 ) ) / 96.0f;
	out.speed = from.byte ( 50 );
	out.tempo = from.byte ( 51 );

	if ( orders > TRACKED_ORDERS_MOST || instruments > 255 || samples > 255 || patterns > 254 || lists + ( static_cast < int64_t > ( instruments ) + samples + patterns ) * 4 > from.size ) {

		why = stock::text ( "the file ends inside its lists" );

		return false;

	}

	if ( ( flags & 4 ) != 0 && from.little ( 42 ) < 0x200 ) {

		why = stock::text ( "its instruments are of a version before 2.00, which is not read" );

		return false;

	}

	for ( int32_t i = 0; i < orders; i++ )
		out.orders.push ( from.byte ( 192 + i ) );

	for ( int32_t i = 0; i < TRACKED_CHANNELS_MOST; i++ ) {

		int32_t place = from.byte ( 64 + i ) & 127;

		out.places [ i ] = ( flags & 1 ) == 0 || place > 64 ? 128 : place * 4;
		out.volumes [ i ] = ( from.byte ( 64 + i ) & 128 ) != 0 ? 0 : stock::min ( static_cast < int32_t > ( from.byte ( 128 + i ) ), 64 );

	}

	for ( int32_t i = 0; i < samples; i++ )
		it_file_sample ( from, from.wide ( lists + ( static_cast < int64_t > ( instruments ) + i ) * 4 ), out );

	for ( int32_t i = 0; i < ( ( flags & 4 ) != 0 ? instruments : samples ); i++ ) {

		tracked_instrument made;

		if ( ( flags & 4 ) != 0 ) {

			it_file_instrument ( from, from.wide ( lists + i * 4 ), out );

			continue;

		}

		made.whole ( i );
		out.instruments.push ( stock::move ( made ) );

	}

	for ( int32_t i = 0; i < patterns; i++ ) {

		if ( !it_file_pattern ( from, from.wide ( lists + ( static_cast < int64_t > ( instruments ) + samples + i ) * 4 ), out ) ) {

			why = stock::text ( "one of its patterns is damaged" );

			return false;

		}

	}

	return true;

}

void sound::it_file_instrument ( const tracked_bytes& from, int64_t at, tracked_song& out ) {

	const tracked_after acts [ 4 ] = { tracked_after::CUT, tracked_after::GO_ON, tracked_after::LIFT, tracked_after::FADE };
	const tracked_after again [ 4 ] = { tracked_after::CUT, tracked_after::LIFT, tracked_after::FADE, tracked_after::CUT };
	tracked_instrument made;

	for ( int32_t i = 0; i < TRACKED_NOTES; i++ ) {

		int32_t sample = from.byte ( at + 65 + i * 2 );

		made.notes [ i ] = static_cast < uint8_t > ( stock::min ( static_cast < int32_t > ( from.byte ( at + 64 + i * 2 ) ), TRACKED_NOTES - 1 ) );
		made.samples [ i ] = static_cast < int16_t > ( sample > 0 && sample <= out.samples.count ( ) ? sample - 1 : -1 );

	}

	made.after = acts [ from.byte ( at + 17 ) & 3 ];
	made.again = from.byte ( at + 18 ) & 3;
	made.again_after = again [ from.byte ( at + 19 ) & 3 ];
	made.fade = from.little ( at + 20 ) / IT_FILE_FADE;
	made.spread = static_cast < int8_t > ( from.byte ( at + 22 ) );
	made.spread_from = from.byte ( at + 23 );
	made.level = stock::min ( static_cast < int32_t > ( from.byte ( at + 24 ) ), 128 );
	made.beside = ( from.byte ( at + 25 ) & 128 ) != 0 ? -1 : stock::min ( from.byte ( at + 25 ) * 4, 256 );
	made.cutoff = ( from.byte ( at + 58 ) & 128 ) != 0 ? from.byte ( at + 58 ) & 127 : -1;
	made.resonance = ( from.byte ( at + 59 ) & 128 ) != 0 ? from.byte ( at + 59 ) & 127 : -1;
	it_file_envelope ( from, at + 304, 0.0f, 64.0f, made.volume );
	it_file_envelope ( from, at + 386, -32.0f, 64.0f, made.place );
	it_file_envelope ( from, at + 468, -32.0f, 64.0f, made.pitch );
	out.instruments.push ( stock::move ( made ) );

}

void sound::it_file_envelope ( const tracked_bytes& from, int64_t at, float least, float span, tracked_envelope& out ) {

	int32_t flags = from.byte ( at );
	int32_t count = stock::min ( static_cast < int32_t > ( from.byte ( at + 1 ) ), IT_FILE_POINTS );

	for ( int32_t i = 0; i < count; i++ ) {

		tracked_point point;

		point.value = ( static_cast < float > ( static_cast < int8_t > ( from.byte ( at + 6 + i * 3 ) ) ) - least ) / span;
		point.tick = from.little ( at + 7 + i * 3 );
		out.points.push ( point );

	}

	out.on = ( flags & 1 ) != 0 && count > 0;
	out.loop = ( flags & 2 ) != 0;
	out.held = ( flags & 4 ) != 0;
	out.carry = ( flags & 8 ) != 0;
	out.filter = ( flags & 128 ) != 0;
	out.loop_first = from.byte ( at + 2 );
	out.loop_last = from.byte ( at + 3 );
	out.held_first = from.byte ( at + 4 );
	out.held_last = from.byte ( at + 5 );

}

void sound::it_file_sample ( const tracked_bytes& from, int64_t at, tracked_song& out ) {

	int32_t flags = from.byte ( at + 18 );
	int32_t kind = from.byte ( at + 46 );
	int64_t frames = stock::min ( from.wide ( at + 48 ), static_cast < int64_t > ( TRACKED_SAMPLE_MOST ) );
	int64_t data = from.wide ( at + 72 );
	bool wide = ( flags & 2 ) != 0;
	int32_t width = wide ? 2 : 1;
	int32_t sum = 0;
	tracked_sample made;

	made.level = stock::min ( static_cast < int32_t > ( from.byte ( at + 17 ) ), 64 );
	made.volume = stock::min ( static_cast < int32_t > ( from.byte ( at + 19 ) ), 64 );
	made.place = ( from.byte ( at + 47 ) & 128 ) != 0 ? stock::min ( ( from.byte ( at + 47 ) & 127 ) * 4, 256 ) : -1;
	made.rate = from.wide ( at + 60 ) >= 256 ? static_cast < double > ( from.wide ( at + 60 ) ) : TRACKED_RATE;
	made.loop.start = static_cast < int32_t > ( stock::min ( from.wide ( at + 52 ), frames ) );
	made.loop.end = static_cast < int32_t > ( stock::min ( from.wide ( at + 56 ), frames ) );
	made.loop.on = ( flags & 16 ) != 0;
	made.loop.both = ( flags & 64 ) != 0;
	made.held.start = static_cast < int32_t > ( stock::min ( from.wide ( at + 64 ), frames ) );
	made.held.end = static_cast < int32_t > ( stock::min ( from.wide ( at + 68 ), frames ) );
	made.held.on = ( flags & 32 ) != 0;
	made.held.both = ( flags & 128 ) != 0;
	made.shake_speed = from.byte ( at + 76 );
	made.shake_depth = from.byte ( at + 77 );
	made.shake_rise = from.byte ( at + 78 );
	made.shake_shape = from.byte ( at + 79 ) & 3;

	if ( ( flags & 1 ) != 0 && ( flags & 8 ) != 0 ) {

		it_file_unpack ( from, data, frames, wide, ( kind & 4 ) != 0, made.data );

	} else if ( ( flags & 1 ) != 0 ) {

		for ( int64_t i = 0; i < frames && data + ( i + 1 ) * width <= from.size; i++ ) {

			int32_t raw = wide ? from.little ( data + i * 2 ) : from.byte ( data + i ) << 8;

			raw = ( kind & 1 ) != 0 ? raw : raw ^ 0x8000;
			sum = ( kind & 4 ) != 0 ? sum + raw : raw;
			made.data.push ( static_cast < float > ( static_cast < int16_t > ( sum ) ) / 32768.0f );

		}

	}

	out.samples.push ( stock::move ( made ) );

}

void sound::it_file_unpack ( const tracked_bytes& from, int64_t at, int64_t frames, bool wide, bool twice, stock::list < float >& out ) {

	int32_t most = wide ? IT_FILE_BLOCK / 2 : IT_FILE_BLOCK;

	while ( out.count ( ) < frames && at + 2 < from.size ) {

		it_bits bits;
		int32_t size = from.little ( at );

		bits.from = from.from + at + 2;
		bits.size = stock::min ( static_cast < int64_t > ( size ), from.size - at - 2 );
		it_file_block ( bits, static_cast < int32_t > ( stock::min ( frames - out.count ( ), static_cast < int64_t > ( most ) ) ), wide, twice, out );
		at += size + 2;

	}

}

void sound::it_file_block ( it_bits& bits, int32_t frames, bool wide, bool twice, stock::list < float >& out ) {

	int32_t widest = wide ? 17 : 9;
	int32_t whole = widest - 1;
	int32_t count = wide ? 4 : 3;
	int32_t beyond = wide ? 8 : 4;
	int32_t width = widest;
	int32_t sum = 0;
	int32_t total = 0;

	for ( int32_t done = 0; done < frames; ) {

		int32_t value = static_cast < int32_t > ( bits.take ( width ) );
		int32_t border = ( ( ( 1 << whole ) - 1 ) >> ( widest - width ) ) - beyond;
		int32_t next = 0;

		if ( bits.over ( ) )
			return;

		if ( width < 7 && value == 1 << ( width - 1 ) )
			next = static_cast < int32_t > ( bits.take ( count ) ) + 1;
		else if ( width >= 7 && width < widest && value > border && value <= border + beyond * 2 )
			next = value - border;

		if ( next > 0 ) {

			width = next < width ? next : next + 1;

			continue;

		}

		if ( width == widest && ( value & 1 << whole ) != 0 ) {

			width = ( value + 1 ) & 255;

			if ( width < 1 || width > widest )
				return;

			continue;

		}

		int32_t top = 32 - stock::min ( width, whole );

		sum += static_cast < int32_t > ( static_cast < uint32_t > ( value ) << top ) >> top;
		total += sum;

		int32_t made = twice ? total : sum;

		out.push ( static_cast < float > ( static_cast < int16_t > ( wide ? made : made << 8 ) ) / 32768.0f );
		done++;

	}

}

bool sound::it_file_pattern ( const tracked_bytes& from, int64_t at, tracked_song& out ) {

	tracked_pattern made;
	tracked_cell last [ TRACKED_CHANNELS_MOST ];
	uint8_t volumes [ TRACKED_CHANNELS_MOST ] = { };
	int32_t masks [ TRACKED_CHANNELS_MOST ] = { };
	int64_t end = at + 8 + from.little ( at );

	made.rows = at > 0 ? from.little ( at + 2 ) : 64;

	if ( made.rows < 1 || made.rows > TRACKED_ROWS_MOST )
		return false;

	made.cells.resize ( made.rows * out.channels );
	at = at > 0 ? at + 8 : from.size;

	for ( int32_t row = 0; row < made.rows && at < end && at < from.size; ) {

		int32_t head = from.byte ( at++ );
		int32_t channel = ( head - 1 ) & 63;

		if ( head == 0 ) {

			row++;

			continue;

		}

		if ( ( head & 128 ) != 0 )
			masks [ channel ] = from.byte ( at++ );

		tracked_cell& cell = made.cells [ row * out.channels + channel ];
		tracked_cell& kept = last [ channel ];
		int32_t mask = masks [ channel ];

		if ( ( mask & 1 ) != 0 ) {

			int32_t note = from.byte ( at++ );

			kept.note = static_cast < uint8_t > ( note < TRACKED_NOTES ? note + 1 : note >= TRACKED_NOTE_CUT ? note : TRACKED_NOTE_FADE );

		}

		if ( ( mask & 2 ) != 0 )
			kept.instrument = from.byte ( at++ );

		if ( ( mask & 4 ) != 0 )
			volumes [ channel ] = from.byte ( at++ );

		if ( ( mask & 8 ) != 0 ) {

			kept.effects [ 0 ] = letters_effect ( from.byte ( at ), from.byte ( at + 1 ), tracked_kind::IT );
			at += 2;

		}

		if ( ( mask & 0x11 ) != 0 )
			cell.note = kept.note;

		if ( ( mask & 0x22 ) != 0 )
			cell.instrument = kept.instrument;

		if ( ( mask & 0x44 ) != 0 )
			it_file_volume ( volumes [ channel ], cell );

		if ( ( mask & 0x88 ) != 0 )
			cell.effects [ 0 ] = kept.effects [ 0 ];

	}

	out.patterns.push ( stock::move ( made ) );

	return true;

}

void sound::it_file_volume ( int32_t value, tracked_cell& cell ) {

	const uint8_t glides [ 10 ] = { 0, 1, 4, 8, 16, 32, 64, 96, 128, 255 };
	tracked_effect& out = cell.effects [ 1 ];

	if ( value <= 64 ) {

		cell.volume = static_cast < uint8_t > ( value );

	} else if ( value < 125 ) {

		const tracked_act acts [ 6 ] = { tracked_act::FINE_FADE_UP, tracked_act::FINE_FADE_DOWN, tracked_act::FADE, tracked_act::FADE, tracked_act::SLIDE_DOWN, tracked_act::SLIDE_UP };
		int32_t group = ( value - 65 ) / 10;
		int32_t low = ( value - 65 ) % 10;

		out.act = acts [ group ];
		out.value = static_cast < uint8_t > ( group == 2 ? low << 4 : group > 3 ? low * 4 : low );

	} else if ( value >= 128 && value <= 192 ) {

		out.act = tracked_act::PLACE;
		out.value = static_cast < uint8_t > ( stock::min ( ( value - 128 ) * 4, 255 ) );

	} else if ( value >= 193 && value <= 202 ) {

		out.act = tracked_act::GLIDE;
		out.value = glides [ value - 193 ];

	} else if ( value >= 203 && value <= 212 ) {

		out.act = tracked_act::VIBRATO;
		out.value = static_cast < uint8_t > ( value - 203 );

	}

}