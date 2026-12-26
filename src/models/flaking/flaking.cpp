#include "models/flaking/flaking.h"
#include "content/cooking/serving/serving.h"
#include "jobs/crew/crew.h"
#include "jobs/loops/loops.h"
#include "os/time/clock/clock.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::flaking_fits ( const model& made ) {

	if ( !made.binds.empty ( ) || !made.morphs.empty ( ) || !made.sways.empty ( ) )
		return false;

	for ( const model_part& part : made.parts )
		if ( part.index_count / 3 >= FLAKING_TRIANGLES_LEAST )
			return true;

	return false;

}

void models::flaking_apply ( model& made ) {

	coarse_welds welds;
	float size = 0.0f;

	for ( int32_t c = 0; c < 3; c++ )
		size = stock::max ( size, made.high [ c ] - made.low [ c ] );

	made.flakes.clear ( );
	made.flake_indices.clear ( );
	coarsening_weld ( made, welds );

	for ( model_part& part : made.parts ) {

		part.first_flake = made.flakes.count ( );
		part.flake_count = 0;

		if ( part.index_count / 3 < FLAKING_TRIANGLES_LEAST )
			continue;

		flaking_part ( made, part, welds, size );
		part.flake_count = made.flakes.count ( ) - part.first_flake;

	}

}

void models::flaking_ready ( model& made, const stock::text& path ) {

	if ( !flaking_fits ( made ) ) {

		made.remark = stock::writer ( ).add ( made.remark ).add ( made.remark.empty ( ) ? "" : "; " ).add ( "only still shapes of 1,024 triangles and more are split into flakes" ).take ( );

		return;

	}

	stock::writer words;
	content::served_root found;
	content::noted_file note;
	stock::list < uint8_t > bytes;
	int64_t started = os::clock_now ( );

	words.add ( FLAKING_WORDS ).add ( " " ).hex ( stock::hash_bytes ( made.indices.data ( ), static_cast < int64_t > ( made.indices.count ( ) ) * 4 ), 16 );

	for ( const model_part& part : made.parts )
		words.add ( " " ).number ( part.first_index ).add ( " " ).number ( part.index_count );

	const uint8_t* points = reinterpret_cast < const uint8_t* > ( made.vertices.data ( ) );
	content::cache_key key = content::cache_key_of ( points, static_cast < int64_t > ( made.vertices.count ( ) ) * static_cast < int64_t > ( sizeof ( model_vertex ) ), content::asset_kind::MODEL, words.take ( ) );

	note.path = path;
	note.kind = content::asset_kind::MODEL;
	content::serving_found ( stock::path_normalize ( path ), found );

	if ( !content::serving_kept ( found, key, bytes, note ) || !flaking_unpack ( bytes, made ) ) {

		note.how = content::noted_how::MADE;
		flaking_apply ( made );

		if ( !flaking_pack ( made, bytes ) )
			return;

	}

	note.to = bytes.count ( );
	note.took = os::clock_now ( ) - started;
	content::serving_keep ( found, key, bytes, note );

}

void models::flaking_part ( model& made, model_part& part, coarse_welds& welds, float size ) {

	stock::list < flake_piece > pieces;
	stock::list < int32_t > level;
	stock::list < uint32_t > corners;
	stock::list < float > strayed;
	jobs::pool* crew = jobs::crew_hold ( );

	for ( int32_t i = part.first_index; i < part.first_index + part.index_count; i++ )
		corners.push ( static_cast < uint32_t > ( welds.twin [ static_cast < int32_t > ( made.indices [ i ] ) ] ) );

	flaking_split ( made, corners, pieces );
	strayed.fill ( made.vertices.count ( ), 0.0f );

	for ( int32_t i = 0; i < pieces.count ( ); i++ )
		level.push ( i );

	for ( int32_t step = 0; step < FLAKING_LEVELS_MOST && level.count ( ) > 1; step++ ) {

		stock::list < flake_group > groups;
		stock::list < int32_t > touched;
		stock::list < int32_t > owners;
		stock::list < int32_t > next;
		bool any = false;

		flaking_groups ( pieces, level, welds, groups );

		for ( int32_t g = 0; g < groups.count ( ); g++ ) {

			for ( int32_t p : groups [ g ].pieces ) {

				for ( uint32_t corner : pieces [ p ].corners ) {

					int32_t place = welds.place [ static_cast < int32_t > ( corner ) ];

					if ( welds.owner [ place ] == COARSENING_SHARED )
						continue;

					if ( welds.owner [ place ] >= 0 ) {

						touched.push ( place );
						owners.push ( welds.owner [ place ] );
						welds.owner [ place ] = -3 - g;

					} else if ( welds.owner [ place ] != -3 - g ) {

						welds.owner [ place ] = COARSENING_SHARED;

					}

				}

			}

		}

		for ( flake_group& group : groups ) {

			stock::list < uint32_t > all;

			for ( int32_t p : group.pieces )
				all.add ( pieces [ p ].corners.data ( ), pieces [ p ].corners.count ( ) );

			coarsening_begin ( made, all.data ( ), all.count ( ), welds, group.work );
			group.work.size = size;
			group.work.turns = FLAKING_TURNS;

			for ( coarse_place& spot : group.work.spots )
				spot.off = strayed [ spot.vertex ];

			flaking_around ( pieces, group.pieces, group.ball );

		}

		if ( crew )
			jobs::parallel_for ( *crew, groups.count ( ), 1, [ & ] ( const jobs::piece& one ) {

				flaking_coarsen ( made, pieces, groups [ static_cast < int32_t > ( one.begin ) ] );

			} );
		else
			for ( flake_group& group : groups )
				flaking_coarsen ( made, pieces, group );

		for ( int32_t i = 0; i < touched.count ( ); i++ )
			welds.owner [ touched [ i ] ] = owners [ i ];

		for ( flake_group& group : groups ) {

			if ( !group.fine ) {

				next.add ( group.pieces.data ( ), group.pieces.count ( ) );

				continue;

			}

			any = true;

			for ( const coarse_place& spot : group.work.spots )
				strayed [ spot.vertex ] = stock::max ( strayed [ spot.vertex ], spot.off );

			group.work = coarse_mesh ( );

			for ( int32_t p : group.pieces ) {

				stock::bytes_copy ( pieces [ p ].parent, group.ball, 16 );
				pieces [ p ].parent_error = group.error;
				flaking_put ( made, pieces [ p ] );
				pieces [ p ].corners = stock::list < uint32_t > ( );

			}

			for ( flake_piece& one : group.made ) {

				next.push ( pieces.count ( ) );
				pieces.push ( stock::move ( one ) );

			}

		}

		level = stock::move ( next );

		if ( !any )
			break;

	}

	for ( int32_t p : level )
		flaking_put ( made, pieces [ p ] );

	if ( crew )
		jobs::crew_release ( crew );

}

void models::flaking_split ( const model& made, const stock::list < uint32_t >& corners, stock::list < flake_piece >& out ) {

	stock::list < float > middles;
	stock::list < int32_t > order;
	int32_t first = out.count ( );

	for ( int32_t i = 0; i + 2 < corners.count ( ); i += 3 ) {

		order.push ( i / 3 );

		for ( int32_t c = 0; c < 3; c++ )
			middles.push ( made.vertices [ static_cast < int32_t > ( corners [ i ] ) ].position [ c ] + made.vertices [ static_cast < int32_t > ( corners [ i + 1 ] ) ].position [ c ] + made.vertices [ static_cast < int32_t > ( corners [ i + 2 ] ) ].position [ c ] );

	}

	flaking_cut ( middles, order, 0, order.count ( ), corners, out );

	for ( int32_t i = first; i < out.count ( ); i++ ) {

		flaking_ball ( made, out [ i ].corners, out [ i ].ball );
		stock::bytes_copy ( out [ i ].own, out [ i ].ball, 16 );

	}

}

void models::flaking_cut ( const stock::list < float >& middles, stock::list < int32_t >& order, int32_t first, int32_t count, const stock::list < uint32_t >& corners, stock::list < flake_piece >& out ) {

	if ( count <= 0 )
		return;

	if ( count <= FLAKING_TRIANGLES ) {

		flake_piece made;

		for ( int32_t i = first; i < first + count; i++ )
			made.corners.add ( corners.data ( ) + order [ i ] * 3, 3 );

		out.push ( stock::move ( made ) );

		return;

	}

	float low [ 3 ];
	float high [ 3 ];
	int32_t axis = 0;

	for ( int32_t i = first; i < first + count; i++ ) {

		for ( int32_t c = 0; c < 3; c++ ) {

			float at = middles [ order [ i ] * 3 + c ];

			low [ c ] = i == first ? at : stock::min ( low [ c ], at );
			high [ c ] = i == first ? at : stock::max ( high [ c ], at );

		}

	}

	for ( int32_t c = 1; c < 3; c++ )
		if ( high [ c ] - low [ c ] > high [ axis ] - low [ axis ] )
			axis = c;

	stock::list < uint64_t > keys;
	stock::list < int32_t > sorted;
	float scale = 4294967000.0f / stock::max ( high [ axis ] - low [ axis ], 1.0e-20f );

	for ( int32_t i = first; i < first + count; i++ ) {

		keys.push ( static_cast < uint64_t > ( ( middles [ order [ i ] * 3 + axis ] - low [ axis ] ) * scale ) );
		sorted.push ( order [ i ] );

	}

	stock::sort_by_keys ( keys, sorted );
	stock::bytes_copy ( order.data ( ) + first, sorted.data ( ), static_cast < int64_t > ( count ) * 4 );

	int32_t left = ( ( count + FLAKING_TRIANGLES - 1 ) / FLAKING_TRIANGLES + 1 ) / 2 * FLAKING_TRIANGLES;

	flaking_cut ( middles, order, first, left, corners, out );
	flaking_cut ( middles, order, first + left, count - left, corners, out );

}

void models::flaking_ball ( const model& made, const stock::list < uint32_t >& corners, float* out ) {

	float low [ 3 ] = { };
	float high [ 3 ] = { };
	float most = 0.0f;

	for ( int32_t i = 0; i < corners.count ( ); i++ ) {

		const float* at = made.vertices [ static_cast < int32_t > ( corners [ i ] ) ].position;

		for ( int32_t c = 0; c < 3; c++ ) {

			low [ c ] = i == 0 ? at [ c ] : stock::min ( low [ c ], at [ c ] );
			high [ c ] = i == 0 ? at [ c ] : stock::max ( high [ c ], at [ c ] );

		}

	}

	for ( int32_t c = 0; c < 3; c++ )
		out [ c ] = ( low [ c ] + high [ c ] ) * 0.5f;

	for ( uint32_t corner : corners ) {

		const float* at = made.vertices [ static_cast < int32_t > ( corner ) ].position;
		float apart = 0.0f;

		for ( int32_t c = 0; c < 3; c++ )
			apart += ( at [ c ] - out [ c ] ) * ( at [ c ] - out [ c ] );

		most = stock::max ( most, apart );

	}

	out [ 3 ] = stock::sqrt ( most ) * FLAKING_WIDER;

}

void models::flaking_around ( const stock::list < flake_piece >& pieces, const stock::list < int32_t >& which, float* out ) {

	float low [ 3 ] = { };
	float high [ 3 ] = { };

	for ( int32_t i = 0; i < which.count ( ); i++ ) {

		const float* own = pieces [ which [ i ] ].own;

		for ( int32_t c = 0; c < 3; c++ ) {

			low [ c ] = i == 0 ? own [ c ] - own [ 3 ] : stock::min ( low [ c ], own [ c ] - own [ 3 ] );
			high [ c ] = i == 0 ? own [ c ] + own [ 3 ] : stock::max ( high [ c ], own [ c ] + own [ 3 ] );

		}

	}

	for ( int32_t c = 0; c < 3; c++ )
		out [ c ] = ( low [ c ] + high [ c ] ) * 0.5f;

	out [ 3 ] = 0.0f;

	for ( int32_t p : which ) {

		const float* own = pieces [ p ].own;
		float apart = 0.0f;

		for ( int32_t c = 0; c < 3; c++ )
			apart += ( own [ c ] - out [ c ] ) * ( own [ c ] - out [ c ] );

		out [ 3 ] = stock::max ( out [ 3 ], ( stock::sqrt ( apart ) + own [ 3 ] ) * FLAKING_WIDER );

	}

}

void models::flaking_sides ( const stock::list < flake_piece >& pieces, const stock::list < int32_t >& level, const coarse_welds& welds, stock::list < int32_t >& firsts, stock::list < flake_side >& out ) {

	stock::list < uint64_t > keys;
	stock::list < int32_t > owners;
	stock::list < uint64_t > pairs;
	stock::list < int32_t > spare;

	for ( int32_t i = 0; i < level.count ( ); i++ ) {

		const stock::list < uint32_t >& corners = pieces [ level [ i ] ].corners;

		for ( int32_t k = 0; k < corners.count ( ); k++ ) {

			uint64_t a = static_cast < uint64_t > ( welds.place [ static_cast < int32_t > ( corners [ k ] ) ] );
			uint64_t b = static_cast < uint64_t > ( welds.place [ static_cast < int32_t > ( corners [ k / 3 * 3 + ( k + 1 ) % 3 ] ) ] );

			keys.push ( a < b ? a << 32 | b : b << 32 | a );
			owners.push ( i );

		}

	}

	stock::sort_by_keys ( keys, owners );

	for ( int32_t i = 0; i < keys.count ( ); i++ ) {

		for ( int32_t k = i + 1; k < keys.count ( ) && keys [ k ] == keys [ i ]; k++ ) {

			if ( owners [ k ] == owners [ i ] )
				continue;

			pairs.push ( static_cast < uint64_t > ( owners [ i ] ) << 32 | static_cast < uint64_t > ( owners [ k ] ) );
			pairs.push ( static_cast < uint64_t > ( owners [ k ] ) << 32 | static_cast < uint64_t > ( owners [ i ] ) );
			spare.push ( 0 );
			spare.push ( 0 );

		}

	}

	stock::sort_by_keys ( pairs, spare );
	firsts.fill ( level.count ( ) + 1, 0 );
	out.clear ( );

	for ( int32_t i = 0, end = 0; i < pairs.count ( ); i = end ) {

		int32_t from = static_cast < int32_t > ( pairs [ i ] >> 32 );

		for ( end = i; end < pairs.count ( ) && pairs [ end ] == pairs [ i ]; )
			end++;

		out.push ( { static_cast < int32_t > ( pairs [ i ] & 0xFFFFFFFFull ), end - i } );
		firsts [ from + 1 ] = out.count ( );

	}

	for ( int32_t i = 0; i < level.count ( ); i++ )
		firsts [ i + 1 ] = stock::max ( firsts [ i + 1 ], firsts [ i ] );

}

void models::flaking_groups ( const stock::list < flake_piece >& pieces, const stock::list < int32_t >& level, const coarse_welds& welds, stock::list < flake_group >& out ) {

	stock::list < int32_t > firsts;
	stock::list < flake_side > sides;
	stock::list < bool > taken;
	stock::list < int32_t > shared;
	stock::list < int32_t > near;

	flaking_sides ( pieces, level, welds, firsts, sides );
	taken.fill ( level.count ( ), false );
	shared.fill ( level.count ( ), 0 );

	for ( int32_t seed = 0; seed < level.count ( ); seed++ ) {

		if ( taken [ seed ] )
			continue;

		flake_group group;
		int32_t next = seed;

		near.clear ( );

		while ( next >= 0 ) {

			taken [ next ] = true;
			group.pieces.push ( level [ next ] );

			for ( int32_t s = firsts [ next ]; s < firsts [ next + 1 ]; s++ ) {

				if ( shared [ sides [ s ].other ] == 0 )
					near.push ( sides [ s ].other );

				shared [ sides [ s ].other ] += sides [ s ].edges;

			}

			next = -1;

			if ( group.pieces.count ( ) == FLAKING_GROUP )
				break;

			for ( int32_t one : near )
				if ( !taken [ one ] && ( next < 0 || shared [ one ] > shared [ next ] ) )
					next = one;

			if ( next < 0 )
				next = flaking_nearest ( pieces, level, taken, seed );

		}

		for ( int32_t one : near )
			shared [ one ] = 0;

		out.push ( stock::move ( group ) );

	}

}

int32_t models::flaking_nearest ( const stock::list < flake_piece >& pieces, const stock::list < int32_t >& level, const stock::list < bool >& taken, int32_t seed ) {

	const float* middle = pieces [ level [ seed ] ].ball;
	int32_t looked = 0;
	int32_t found = -1;
	float nearest = 0.0f;

	for ( int32_t i = seed + 1; i < level.count ( ) && looked < FLAKING_LOOK_AHEAD; i++ ) {

		if ( taken [ i ] )
			continue;

		const float* at = pieces [ level [ i ] ].ball;
		float apart = 0.0f;

		for ( int32_t c = 0; c < 3; c++ )
			apart += ( at [ c ] - middle [ c ] ) * ( at [ c ] - middle [ c ] );

		if ( looked++ == 0 || apart < nearest ) {

			nearest = apart;
			found = i;

		}

	}

	return found;

}

void models::flaking_coarsen ( const model& made, const stock::list < flake_piece >& pieces, flake_group& group ) {

	coarse_mesh& work = group.work;
	int32_t before = work.indices.count ( ) / 3;
	stock::list < uint32_t > corners;

	for ( int32_t p : group.pieces )
		group.error = stock::max ( group.error, pieces [ p ].own_error );

	while ( coarsening_pass ( work, before / 2, work.size * FLAKING_ERROR_MOST ) ) { }

	group.error = stock::max ( group.error, coarsening_error ( work ) );

	for ( int32_t corner : work.indices )
		corners.push ( static_cast < uint32_t > ( work.vertices [ corner ] ) );

	int32_t left = corners.count ( ) / 3;

	if ( left > 0 && static_cast < float > ( left ) <= static_cast < float > ( before ) * FLAKING_WORTH )
		flaking_split ( made, corners, group.made );

	group.fine = !group.made.empty ( ) && group.made.count ( ) <= group.pieces.count ( );

	for ( flake_piece& one : group.made ) {

		stock::bytes_copy ( one.own, group.ball, 16 );
		one.own_error = group.error;

	}

}

void models::flaking_put ( model& made, const flake_piece& from ) {

	model_flake one;

	for ( int32_t i = 0; i < from.corners.count ( ); i++ ) {

		const float* at = made.vertices [ static_cast < int32_t > ( from.corners [ i ] ) ].position;

		for ( int32_t c = 0; c < 3; c++ ) {

			one.middle [ c ] = i == 0 ? at [ c ] : stock::min ( one.middle [ c ], at [ c ] );
			one.half [ c ] = i == 0 ? at [ c ] : stock::max ( one.half [ c ], at [ c ] );

		}

	}

	for ( int32_t c = 0; c < 3; c++ ) {

		float low = one.middle [ c ];
		float high = one.half [ c ];

		one.middle [ c ] = ( low + high ) * 0.5f;
		one.half [ c ] = stock::max ( high - one.middle [ c ], one.middle [ c ] - low );

	}

	one.first_index = static_cast < uint32_t > ( made.flake_indices.count ( ) );
	one.index_count = static_cast < uint32_t > ( from.corners.count ( ) );
	stock::bytes_copy ( one.own, from.own, 16 );
	stock::bytes_copy ( one.parent, from.parent_error < FLAKING_ENDLESS ? from.parent : from.own, 16 );
	one.own_error = from.own_error;
	one.parent_error = from.parent_error;
	made.flakes.push ( one );
	made.flake_indices.add ( from.corners.data ( ), from.corners.count ( ) );

}

bool models::flaking_sound ( const model& made ) {

	for ( const model_part& part : made.parts )
		if ( part.first_flake < 0 || part.flake_count < 0 || part.flake_count > made.flakes.count ( ) - part.first_flake )
			return false;

	for ( const model_flake& one : made.flakes )
		if ( one.index_count > FLAKING_TRIANGLES * 3 || one.index_count % 3 != 0 || static_cast < uint64_t > ( one.first_index ) + one.index_count > static_cast < uint64_t > ( made.flake_indices.count ( ) ) )
			return false;

	for ( uint32_t corner : made.flake_indices )
		if ( corner >= static_cast < uint32_t > ( made.vertices.count ( ) ) )
			return false;

	return true;

}

bool models::flaking_pack ( const model& from, stock::list < uint8_t >& out ) {

	const int32_t counts [ 3 ] = { from.parts.count ( ), from.flakes.count ( ), from.flake_indices.count ( ) };
	int64_t size = 12 + static_cast < int64_t > ( counts [ 0 ] ) * 8 + static_cast < int64_t > ( counts [ 1 ] ) * static_cast < int64_t > ( sizeof ( model_flake ) ) + static_cast < int64_t > ( counts [ 2 ] ) * 4;

	out.clear ( );

	if ( size > 0x70000000ll )
		return false;

	out.add ( reinterpret_cast < const uint8_t* > ( counts ), 12 );

	for ( const model_part& part : from.parts ) {

		const int32_t range [ 2 ] = { part.first_flake, part.flake_count };

		out.add ( reinterpret_cast < const uint8_t* > ( range ), 8 );

	}

	out.add ( reinterpret_cast < const uint8_t* > ( from.flakes.data ( ) ), counts [ 1 ] * static_cast < int32_t > ( sizeof ( model_flake ) ) );
	out.add ( reinterpret_cast < const uint8_t* > ( from.flake_indices.data ( ) ), counts [ 2 ] * 4 );

	return true;

}

bool models::flaking_unpack ( const stock::list < uint8_t >& from, model& made ) {

	int32_t counts [ 3 ] = { };

	if ( from.count ( ) < 12 )
		return false;

	stock::bytes_copy ( counts, from.data ( ), 12 );

	int64_t flakes = static_cast < int64_t > ( counts [ 1 ] ) * static_cast < int64_t > ( sizeof ( model_flake ) );

	if ( counts [ 0 ] != made.parts.count ( ) || counts [ 1 ] < 0 || counts [ 2 ] < 0 || 12 + static_cast < int64_t > ( counts [ 0 ] ) * 8 + flakes + static_cast < int64_t > ( counts [ 2 ] ) * 4 != from.count ( ) )
		return false;

	const uint8_t* at = from.data ( ) + 12;

	for ( model_part& part : made.parts ) {

		stock::bytes_copy ( &part.first_flake, at, 4 );
		stock::bytes_copy ( &part.flake_count, at + 4, 4 );
		at += 8;

	}

	made.flakes.resize ( counts [ 1 ] );
	made.flake_indices.resize ( counts [ 2 ] );
	stock::bytes_copy ( made.flakes.data ( ), at, flakes );
	stock::bytes_copy ( made.flake_indices.data ( ), at + flakes, static_cast < int64_t > ( counts [ 2 ] ) * 4 );

	if ( flaking_sound ( made ) )
		return true;

	made.flakes.clear ( );
	made.flake_indices.clear ( );

	for ( model_part& part : made.parts )
		part.flake_count = 0;

	return false;

}