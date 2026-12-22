#include "animation/clips/clips.h"
#include "animation/channels/channels.h"
#include "world/cells/cells.h"
#include "world/store/store.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool animation::clips_is ( const world::world& in, world::entity one ) {

	return in.types.clip_2d >= 0 && world::world_has ( in, one, in.types.clip_2d );

}

bool animation::clips_decode ( const uint8_t* bytes, int32_t size, int32_t names, stock::list < clip_track >& out, stock::text& why ) {

	uint32_t count = 0;
	int32_t at = 4;

	out.clear ( );

	if ( size == 0 )
		return true;

	if ( !bytes || size < 4 ) {

		why = stock::text ( stock::writer ( ).add ( "the tracks hold " ).number ( size ).add ( " bytes, too few for their count" ).get ( ) );

		return false;

	}

	stock::bytes_copy ( &count, bytes, 4 );

	if ( count > CLIPS_TRACKS_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "the clip claims " ).natural ( count ).add ( " tracks, at most " ).number ( CLIPS_TRACKS_MOST ).get ( ) );

		return false;

	}

	for ( uint32_t t = 0; t < count; t++ ) {

		clip_track track;
		uint32_t keys = 0;

		if ( at + CLIPS_TRACK_BYTES > size ) {

			why = stock::text ( stock::writer ( ).add ( "track " ).natural ( t ).add ( " is cut off at byte " ).number ( at ).get ( ) );

			return false;

		}

		stock::bytes_copy ( &track.target, bytes + at, 4 );
		stock::bytes_copy ( &track.channel, bytes + at + 4, 4 );
		stock::bytes_copy ( &keys, bytes + at + 8, 4 );
		at += CLIPS_TRACK_BYTES;

		if ( track.target != CLIPS_SELF && track.target >= static_cast < uint32_t > ( names ) ) {

			why = stock::text ( stock::writer ( ).add ( "track " ).natural ( t ).add ( " names line " ).natural ( track.target ).add ( " of the clip's names, which has " ).number ( names ).get ( ) );

			return false;

		}

		if ( track.channel >= CHANNELS_FIELD && track.channel - CHANNELS_FIELD >= static_cast < uint32_t > ( names ) ) {

			why = stock::text ( stock::writer ( ).add ( "track " ).natural ( t ).add ( " moves the field on line " ).natural ( track.channel - CHANNELS_FIELD ).add ( " of the clip's names, which has " ).number ( names ).get ( ) );

			return false;

		}

		if ( track.channel >= CHANNELS_COUNT && track.channel < CHANNELS_FIELD ) {

			why = stock::text ( stock::writer ( ).add ( "track " ).natural ( t ).add ( " moves channel " ).natural ( track.channel ).add ( ", which is not one" ).get ( ) );

			return false;

		}

		if ( keys > CLIPS_KEYS_MOST || static_cast < int64_t > ( at ) + static_cast < int64_t > ( keys ) * CLIPS_KEY_BYTES > static_cast < int64_t > ( size ) ) {

			why = stock::text ( stock::writer ( ).add ( "track " ).natural ( t ).add ( " claims " ).natural ( keys ).add ( " keys but the bytes end after " ).number ( ( size - at ) / CLIPS_KEY_BYTES ).add ( " of them" ).get ( ) );

			return false;

		}

		for ( uint32_t k = 0; k < keys; k++ ) {

			clip_key key;
			float numbers [ 7 ] = { };

			stock::bytes_copy ( numbers, bytes + at, 8 );
			stock::bytes_copy ( &key.curve, bytes + at + 8, 4 );
			stock::bytes_copy ( numbers + 3, bytes + at + 12, 16 );
			at += CLIPS_KEY_BYTES;
			key.time = numbers [ 0 ];
			key.value = numbers [ 1 ];

			for ( int32_t h = 0; h < 4; h++ )
				key.handles [ h ] = numbers [ 3 + h ];

			bool finite = stock::is_finite ( key.time ) && stock::is_finite ( key.value );

			for ( int32_t h = 0; h < 4; h++ )
				finite = finite && stock::is_finite ( key.handles [ h ] );

			if ( !finite ) {

				why = stock::text ( stock::writer ( ).add ( "key " ).natural ( k ).add ( " of track " ).natural ( t ).add ( " is not a number" ).get ( ) );

				return false;

			}

			if ( key.time < 0.0f || ( !track.keys.empty ( ) && !( key.time > track.keys.back ( ).time ) ) ) {

				why = stock::text ( stock::writer ( ).add ( "key " ).natural ( k ).add ( " of track " ).natural ( t ).add ( " comes at " ).real ( key.time ).add ( track.keys.empty ( ) ? ", before the start" : ", not after the key before it" ).get ( ) );

				return false;

			}

			if ( key.curve >= CLIPS_CURVES ) {

				why = stock::text ( stock::writer ( ).add ( "key " ).natural ( k ).add ( " of track " ).natural ( t ).add ( " has curve " ).natural ( key.curve ).add ( "; curves are 0 linear, 1 step and 2 bezier" ).get ( ) );

				return false;

			}

			if ( key.handles [ 0 ] < 0.0f || key.handles [ 0 ] > 1.0f || key.handles [ 2 ] < 0.0f || key.handles [ 2 ] > 1.0f ) {

				why = stock::text ( stock::writer ( ).add ( "the bezier handles of key " ).natural ( k ).add ( " of track " ).natural ( t ).add ( " lean outside its span" ).get ( ) );

				return false;

			}

			bool named = track.channel == CHANNELS_PICTURE || track.channel == CHANNELS_EVENT;

			if ( named && ( key.value != stock::floor ( key.value ) || key.value < -1.0f || key.value >= static_cast < float > ( names ) ) ) {

				why = stock::text ( stock::writer ( ).add ( "key " ).natural ( k ).add ( " of track " ).natural ( t ).add ( " names line " ).real ( key.value ).add ( " of the clip's names, which has " ).number ( names ).get ( ) );

				return false;

			}

			track.keys.push ( key );

		}

		out.push ( stock::move ( track ) );

	}

	if ( at != size ) {

		why = stock::text ( stock::writer ( ).add ( "the tracks hold " ).number ( size - at ).add ( " bytes past their last key" ).get ( ) );

		return false;

	}

	return true;

}

void animation::clips_encode ( const stock::list < clip_track >& tracks, stock::list < uint8_t >& out ) {

	uint32_t count = static_cast < uint32_t > ( tracks.count ( ) );
	int32_t size = 4;

	for ( const clip_track& track : tracks )
		size += CLIPS_TRACK_BYTES + track.keys.count ( ) * CLIPS_KEY_BYTES;

	out.clear ( );

	if ( tracks.empty ( ) )
		return;

	out.fill ( size, 0 );
	stock::bytes_copy ( out.data ( ), &count, 4 );

	int32_t at = 4;

	for ( const clip_track& track : tracks ) {

		uint32_t keys = static_cast < uint32_t > ( track.keys.count ( ) );

		stock::bytes_copy ( out.data ( ) + at, &track.target, 4 );
		stock::bytes_copy ( out.data ( ) + at + 4, &track.channel, 4 );
		stock::bytes_copy ( out.data ( ) + at + 8, &keys, 4 );
		at += CLIPS_TRACK_BYTES;

		for ( const clip_key& key : track.keys ) {

			stock::bytes_copy ( out.data ( ) + at, &key.time, 4 );
			stock::bytes_copy ( out.data ( ) + at + 4, &key.value, 4 );
			stock::bytes_copy ( out.data ( ) + at + 8, &key.curve, 4 );
			stock::bytes_copy ( out.data ( ) + at + 12, key.handles, 16 );
			at += CLIPS_KEY_BYTES;

		}

	}

}

void animation::clips_names_split ( const char* letters, stock::list < stock::text >& out ) {

	out.clear ( );

	if ( !letters || !letters [ 0 ] )
		return;

	int32_t start = 0;

	for ( int32_t i = 0; ; i++ ) {

		if ( letters [ i ] != '\n' && letters [ i ] != 0 )
			continue;

		out.push ( stock::text ( letters + start, i - start ) );
		start = i + 1;

		if ( letters [ i ] == 0 )
			return;

	}

}

stock::text animation::clips_names_join ( const stock::list < stock::text >& names ) {

	stock::writer joined;

	for ( int32_t i = 0; i < names.count ( ); i++ ) {

		if ( i > 0 )
			joined.letter ( '\n' );

		joined.add ( names [ i ] );

	}

	return stock::text ( joined.get ( ), joined.size ( ) );

}

bool animation::clips_read ( const world::world& in, world::entity one, clip_data& out, stock::text& why ) {

	lathe::clip_2d held;

	out = clip_data ( );

	if ( !world::cells_read ( in, one, in.types.clip_2d, held ) ) {

		why = stock::text ( "the entity has no clip_2d" );

		return false;

	}

	out.length = held.length;
	out.rate = held.rate;
	out.loop = held.loop;
	clips_names_split ( world::store_text ( in.data, world::cells_handle ( held.names ) ), out.names );

	if ( !stock::is_finite ( out.length ) || !( out.length > 0.0f ) || out.length > CLIPS_LENGTH_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "a clip is longer than 0 and at most 3600 seconds, this one is " ).real ( out.length ).get ( ) );

		return false;

	}

	if ( !stock::is_finite ( out.rate ) || out.rate < 1.0f || out.rate > 240.0f ) {

		why = stock::text ( stock::writer ( ).add ( "a clip's rate is 1 to 240 frames a second, this one's is " ).real ( out.rate ).get ( ) );

		return false;

	}

	if ( out.names.count ( ) > CLIPS_NAMES_MOST ) {

		why = stock::text ( "a clip holds at most 4096 names" );

		return false;

	}

	world::store_handle tracks = world::cells_handle ( held.tracks );

	return clips_decode ( world::store_bytes ( in.data, tracks ), world::store_size ( in.data, tracks ), out.names.count ( ), out.tracks, why );

}

bool animation::clips_write ( world::world& in, world::entity one, const clip_data& data ) {

	stock::list < uint8_t > bytes;
	stock::text joined = clips_names_join ( data.names );
	lathe::clip_2d held;

	if ( !clips_is ( in, one ) && !world::world_add ( in, one, in.types.clip_2d ) )
		return false;

	if ( !world::cells_read ( in, one, in.types.clip_2d, held ) )
		return false;

	world::store_handle tracks = world::cells_handle ( held.tracks );
	world::store_handle names = world::cells_handle ( held.names );

	clips_encode ( data.tracks, bytes );

	if ( !world::store_put ( in.data, tracks, bytes.data ( ), bytes.count ( ) ) || !world::store_text_set ( in.data, names, joined.get ( ) ) )
		return false;

	world::cells_hold ( held.tracks, tracks );
	world::cells_hold ( held.names, names );
	held.length = data.length;
	held.rate = data.rate;
	held.loop = data.loop;

	return world::cells_write ( in, one, in.types.clip_2d, held );

}

float animation::clips_curve ( const clip_key& from, float share ) {

	if ( from.curve == CLIPS_STEP )
		return 0.0f;

	if ( from.curve != CLIPS_BEZIER )
		return share;

	float low = 0.0f;
	float high = 1.0f;

	for ( int32_t step = 0; step < CLIPS_SOLVE_STEPS; step++ ) {

		float middle = ( low + high ) * 0.5f;
		float rest = 1.0f - middle;
		float x = 3.0f * rest * rest * middle * from.handles [ 0 ] + 3.0f * rest * middle * middle * from.handles [ 2 ] + middle * middle * middle;

		if ( x < share )
			low = middle;
		else
			high = middle;

	}

	float s = ( low + high ) * 0.5f;
	float rest = 1.0f - s;

	return 3.0f * rest * rest * s * from.handles [ 1 ] + 3.0f * rest * s * s * from.handles [ 3 ] + s * s * s;

}

int32_t animation::clips_key_at ( const clip_track& track, float time ) {

	int32_t low = 0;
	int32_t high = track.keys.count ( ) - 1;

	if ( high < 0 || time < track.keys [ 0 ].time )
		return -1;

	while ( low < high ) {

		int32_t middle = ( low + high + 1 ) / 2;

		if ( track.keys [ middle ].time <= time )
			low = middle;
		else
			high = middle - 1;

	}

	return low;

}

float animation::clips_sample ( const clip_track& track, float time ) {

	int32_t count = track.keys.count ( );

	if ( count == 0 )
		return 0.0f;

	int32_t at = clips_key_at ( track, time );

	if ( at < 0 )
		return track.keys [ 0 ].value;

	if ( at >= count - 1 || channels_stepped ( track.channel ) )
		return track.keys [ at ].value;

	const clip_key& from = track.keys [ at ];
	const clip_key& to = track.keys [ at + 1 ];
	float share = ( time - from.time ) / ( to.time - from.time );

	return from.value + ( to.value - from.value ) * clips_curve ( from, share );

}

float animation::clips_wrap ( float time, float length, bool loop ) {

	if ( !( length > 0.0f ) || !stock::is_finite ( time ) )
		return 0.0f;

	if ( !loop )
		return stock::clamp ( time, 0.0f, length );

	if ( time >= 0.0f && time < length )
		return time;

	float placed = stock::fmod ( time, length );

	if ( placed < 0.0f )
		placed += length;

	return placed >= length ? 0.0f : placed;

}

int32_t animation::clips_track_find ( const clip_data& data, uint32_t target, uint32_t channel ) {

	for ( int32_t t = 0; t < data.tracks.count ( ); t++ )
		if ( data.tracks [ t ].target == target && data.tracks [ t ].channel == channel )
			return t;

	return -1;

}

int32_t animation::clips_name_find ( clip_data& data, const char* name, bool add ) {

	for ( int32_t i = 0; i < data.names.count ( ); i++ )
		if ( data.names [ i ] == ( name ? name : "" ) )
			return i;

	if ( !add || data.names.count ( ) >= CLIPS_NAMES_MOST )
		return -1;

	data.names.push ( stock::text ( name ? name : "" ) );

	return data.names.count ( ) - 1;

}

const char* animation::clips_field ( const clip_data& data, uint32_t channel ) {

	uint32_t at = channel - CHANNELS_FIELD;

	return channel >= CHANNELS_FIELD && at < static_cast < uint32_t > ( data.names.count ( ) ) ? data.names [ static_cast < int32_t > ( at ) ].get ( ) : nullptr;

}

const char* animation::clips_channel_name ( const clip_data& data, uint32_t channel ) {

	const char* field = clips_field ( data, channel );

	return field ? field : channels_name ( channel );

}

bool animation::clips_channel_find ( clip_data& data, const char* name, bool add, uint32_t& out ) {

	if ( channels_find ( name, out ) )
		return true;

	if ( !name || stock::text ( name ).find ( "." ) <= 0 )
		return false;

	int32_t at = clips_name_find ( data, name, add );

	if ( at < 0 )
		return false;

	out = CHANNELS_FIELD + static_cast < uint32_t > ( at );

	return true;

}

int32_t animation::clips_key_set ( clip_track& track, const clip_key& key ) {

	for ( int32_t i = 0; i < track.keys.count ( ); i++ ) {

		if ( stock::abs ( track.keys [ i ].time - key.time ) < 1.0e-5f ) {

			track.keys [ i ] = key;

			return i;

		}

		if ( track.keys [ i ].time > key.time ) {

			track.keys.insert ( i, key );

			return i;

		}

	}

	track.keys.push ( key );

	return track.keys.count ( ) - 1;

}

bool animation::clips_key_remove ( clip_track& track, float time ) {

	for ( int32_t i = 0; i < track.keys.count ( ); i++ ) {

		if ( stock::abs ( track.keys [ i ].time - time ) >= 1.0e-5f )
			continue;

		track.keys.remove ( i );

		return true;

	}

	return false;

}

float animation::clips_snap ( float time, float rate ) {

	if ( !( rate > 0.0f ) || !stock::is_finite ( time ) )
		return time;

	return stock::round ( time * rate ) / rate;

}