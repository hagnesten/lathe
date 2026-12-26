#include "animation/webs/webs.h"
#include "stock/containers/table/table.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

double animation::webs_turn ( stock::vector2 a, stock::vector2 b, stock::vector2 c ) {

	return ( static_cast < double > ( b.x ) - static_cast < double > ( a.x ) ) * ( static_cast < double > ( c.y ) - static_cast < double > ( a.y ) ) - ( static_cast < double > ( b.y ) - static_cast < double > ( a.y ) ) * ( static_cast < double > ( c.x ) - static_cast < double > ( a.x ) );

}

bool animation::webs_cross ( stock::vector2 a, stock::vector2 b, stock::vector2 c, stock::vector2 d ) {

	double first = webs_turn ( a, b, c );
	double second = webs_turn ( a, b, d );
	double third = webs_turn ( c, d, a );
	double fourth = webs_turn ( c, d, b );

	return ( ( first > 0.0 && second < 0.0 ) || ( first < 0.0 && second > 0.0 ) ) && ( ( third > 0.0 && fourth < 0.0 ) || ( third < 0.0 && fourth > 0.0 ) );

}

uint64_t animation::webs_key ( int32_t from, int32_t to ) {

	return static_cast < uint64_t > ( static_cast < uint32_t > ( from ) ) << 32 | static_cast < uint32_t > ( to );

}

void animation::webs_sides ( const web& of, stock::list < web_side >& out ) {

	stock::table < uint64_t, int32_t > known;

	out.clear ( );

	for ( int32_t i = 0; i < of.corners.count ( ); i++ )
		known.set ( webs_key ( of.corners [ i ], of.corners [ i / 3 * 3 + ( i + 1 ) % 3 ] ), i );

	for ( int32_t i = 0; i < of.corners.count ( ); i++ ) {

		web_side made;

		made.from = of.corners [ i ];
		made.to = of.corners [ i / 3 * 3 + ( i + 1 ) % 3 ];
		made.beyond = of.corners [ i / 3 * 3 + ( i + 2 ) % 3 ];
		made.corner = i;

		if ( !known.has ( webs_key ( made.to, made.from ) ) )
			out.push ( made );

	}

}

bool animation::webs_whole ( const web& of, stock::text& why ) {

	int32_t count = of.points.count ( );

	if ( count < 3 || count > WEBS_POINTS_MOST || of.corners.count ( ) < 3 || of.corners.count ( ) > WEBS_CORNERS_MOST || of.corners.count ( ) % 3 != 0 ) {

		why = stock::writer ( ).add ( "a mesh has 3 to " ).number ( WEBS_POINTS_MOST ).add ( " points and 1 to " ).number ( WEBS_CORNERS_MOST / 3 ).add ( " triangles, this one has " ).number ( count ).add ( " and " ).number ( of.corners.count ( ) / 3 ).take ( );

		return false;

	}

	for ( int32_t i = 0; i < count; i++ ) {

		stock::vector2 at = of.points [ i ];

		if ( at.x >= 0.0f && at.x <= 1.0f && at.y >= 0.0f && at.y <= 1.0f )
			continue;

		why = stock::writer ( ).add ( "point " ).number ( i ).add ( " of the mesh is outside the picture" ).take ( );

		return false;

	}

	for ( int32_t corner : of.corners ) {

		if ( corner >= 0 && corner < count )
			continue;

		why = stock::writer ( ).add ( "a triangle names point " ).number ( corner ).add ( " but the mesh has " ).number ( count ).take ( );

		return false;

	}

	for ( int32_t t = 0; t + 2 < of.corners.count ( ); t += 3 ) {

		if ( webs_turn ( of.points [ of.corners [ t ] ], of.points [ of.corners [ t + 1 ] ], of.points [ of.corners [ t + 2 ] ] ) > 0.0 )
			continue;

		why = stock::writer ( ).add ( "triangle " ).number ( t / 3 ).add ( " of the mesh is flat or turned over" ).take ( );

		return false;

	}

	return true;

}

bool animation::webs_sound ( const web& of, stock::text& why ) {

	stock::table < uint64_t, int32_t > known;

	if ( !webs_whole ( of, why ) )
		return false;

	for ( int32_t i = 0; i < of.corners.count ( ); i++ ) {

		int32_t base = i / 3 * 3;
		uint64_t key = webs_key ( of.corners [ i ], of.corners [ base + ( i + 1 ) % 3 ] );

		if ( known.has ( key ) ) {

			why = stock::writer ( ).add ( "two triangles of the mesh lie over each other at points " ).number ( of.corners [ i ] ).add ( " and " ).number ( of.corners [ base + ( i + 1 ) % 3 ] ).take ( );

			return false;

		}

		known.set ( key, i );

	}

	return true;

}

int32_t animation::webs_find ( const web& of, stock::vector2 at, web_share& out ) {

	for ( int32_t t = 0; t + 2 < of.corners.count ( ); t += 3 ) {

		stock::vector2 a = of.points [ of.corners [ t ] ];
		stock::vector2 b = of.points [ of.corners [ t + 1 ] ];
		stock::vector2 c = of.points [ of.corners [ t + 2 ] ];
		double whole = webs_turn ( a, b, c );

		if ( !( whole > 0.0 ) )
			continue;

		double parts [ 3 ] = { webs_turn ( b, c, at ) / whole, webs_turn ( c, a, at ) / whole, webs_turn ( a, b, at ) / whole };

		if ( parts [ 0 ] < -1.0e-6 || parts [ 1 ] < -1.0e-6 || parts [ 2 ] < -1.0e-6 )
			continue;

		for ( int32_t i = 0; i < 3; i++ ) {

			out.from [ i ] = of.corners [ t + i ];
			out.part [ i ] = static_cast < float > ( stock::clamp ( parts [ i ], 0.0, 1.0 ) );

		}

		return t;

	}

	return -1;

}

bool animation::webs_near ( const web& of, stock::vector2 at, float reach, int32_t& which ) {

	float nearest = reach * reach;

	which = -1;

	for ( int32_t i = 0; i < of.points.count ( ); i++ ) {

		float across = ( of.points [ i ].x - at.x ) * of.stretch;
		float up = of.points [ i ].y - at.y;
		float far = across * across + up * up;

		if ( far > nearest )
			continue;

		nearest = far;
		which = i;

	}

	return which >= 0;

}

bool animation::webs_open ( const web& of, const stock::list < web_side >& sides, int32_t from, int32_t to, stock::vector2 at ) {

	stock::vector2 a = of.points [ from ];
	stock::vector2 b = of.points [ to ];

	for ( const web_side& side : sides ) {

		stock::vector2 c = of.points [ side.from ];
		stock::vector2 d = of.points [ side.to ];

		if ( side.from != from && side.to != from && webs_cross ( a, at, c, d ) )
			return false;

		if ( side.from != to && side.to != to && webs_cross ( b, at, c, d ) )
			return false;

		if ( side.from != from && side.from != to && webs_turn ( a, at, c ) > 0.0 && webs_turn ( at, b, c ) > 0.0 && webs_turn ( b, a, c ) > 0.0 )
			return false;

	}

	return true;

}

bool animation::webs_beside ( const web& of, stock::vector2 at, web_side& out ) {

	stock::list < web_side > sides;
	double nearest = 0.0;
	bool any = false;

	webs_sides ( of, sides );

	for ( const web_side& side : sides ) {

		stock::vector2 a = of.points [ side.from ];
		stock::vector2 b = of.points [ side.to ];

		if ( webs_turn ( a, b, at ) > -WEBS_LEAST )
			continue;

		double wide = static_cast < double > ( ( b.x - a.x ) * of.stretch );
		double high = static_cast < double > ( b.y - a.y );
		double across = static_cast < double > ( ( at.x - a.x ) * of.stretch );
		double up = static_cast < double > ( at.y - a.y );
		double along = stock::clamp ( ( across * wide + up * high ) / ( wide * wide + high * high ), 0.0, 1.0 );
		double far = ( across - wide * along ) * ( across - wide * along ) + ( up - high * along ) * ( up - high * along );

		if ( ( any && far >= nearest ) || !webs_open ( of, sides, side.from, side.to, at ) )
			continue;

		any = true;
		nearest = far;
		out = side;

	}

	return any;

}

void animation::webs_split ( web& of, int32_t corner, const web_share& share ) {

	int32_t made = of.points.count ( ) - 1;
	int32_t flat = -1;

	for ( int32_t i = 0; i < 3; i++ )
		if ( share.part [ i ] < static_cast < float > ( WEBS_NEAR ) && ( flat < 0 || share.part [ i ] < share.part [ flat ] ) )
			flat = i;

	if ( flat < 0 ) {

		const int32_t a = of.corners [ corner ];
		const int32_t b = of.corners [ corner + 1 ];
		const int32_t c = of.corners [ corner + 2 ];
		const int32_t more [ 6 ] = { b, c, made, c, a, made };

		of.corners [ corner + 2 ] = made;
		of.corners.add ( more, 6 );

		return;

	}

	int32_t from = share.from [ ( flat + 1 ) % 3 ];
	int32_t to = share.from [ ( flat + 2 ) % 3 ];
	int32_t count = of.corners.count ( );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t base = i / 3 * 3;
		int32_t next = base + ( i + 1 ) % 3;
		int32_t a = of.corners [ i ];
		int32_t b = of.corners [ next ];

		if ( !( ( a == from && b == to ) || ( a == to && b == from ) ) )
			continue;

		const int32_t more [ 3 ] = { made, b, of.corners [ base + ( i + 2 ) % 3 ] };

		of.corners [ next ] = made;
		of.corners.add ( more, 3 );
		i = base + 2;

	}

}

bool animation::webs_add ( web& of, stock::vector2 at, web_share& out, stock::text& why ) {

	int32_t which = 0;

	if ( !( at.x >= 0.0f && at.x <= 1.0f && at.y >= 0.0f && at.y <= 1.0f ) ) {

		why = stock::text ( "a point of the mesh lies inside the picture" );

		return false;

	}

	if ( of.points.count ( ) >= WEBS_POINTS_MOST || of.corners.count ( ) + 6 > WEBS_CORNERS_MOST ) {

		why = stock::writer ( ).add ( "the mesh has all the " ).number ( WEBS_POINTS_MOST ).add ( " points it can have" ).take ( );

		return false;

	}

	if ( webs_near ( of, at, static_cast < float > ( WEBS_NEAR ), which ) ) {

		why = stock::writer ( ).add ( "point " ).number ( which ).add ( " is already there" ).take ( );

		return false;

	}

	int32_t corner = webs_find ( of, at, out );

	if ( corner >= 0 ) {

		of.points.push ( at );
		webs_split ( of, corner, out );
		webs_relax ( of );

		return true;

	}

	web_side side;

	if ( !webs_beside ( of, at, side ) ) {

		why = stock::text ( "no side of the mesh reaches that place" );

		return false;

	}

	stock::vector2 a = of.points [ side.from ];
	stock::vector2 b = of.points [ side.to ];
	float wide = ( b.x - a.x ) * of.stretch;
	float high = b.y - a.y;
	float along = stock::clamp ( ( ( at.x - a.x ) * of.stretch * wide + ( at.y - a.y ) * high ) / ( wide * wide + high * high ), 0.0f, 1.0f );
	const int32_t made [ 3 ] = { side.from, of.points.count ( ), side.to };

	out = web_share ( );
	out.from [ 0 ] = side.from;
	out.from [ 1 ] = side.to;
	out.from [ 2 ] = side.from;
	out.part [ 0 ] = 1.0f - along;
	out.part [ 1 ] = along;
	of.points.push ( at );
	of.corners.add ( made, 3 );
	webs_relax ( of );

	return true;

}

bool animation::webs_fits ( const web& of, int32_t which ) {

	stock::list < web_side > sides;

	for ( int32_t t = 0; t + 2 < of.corners.count ( ); t += 3 ) {

		bool mine = of.corners [ t ] == which || of.corners [ t + 1 ] == which || of.corners [ t + 2 ] == which;

		if ( mine && !( webs_turn ( of.points [ of.corners [ t ] ], of.points [ of.corners [ t + 1 ] ], of.points [ of.corners [ t + 2 ] ] ) > WEBS_LEAST ) )
			return false;

	}

	webs_sides ( of, sides );

	for ( const web_side& mine : sides ) {

		if ( mine.from != which && mine.to != which )
			continue;

		for ( const web_side& other : sides )
			if ( other.from != mine.from && other.from != mine.to && other.to != mine.from && other.to != mine.to && webs_cross ( of.points [ mine.from ], of.points [ mine.to ], of.points [ other.from ], of.points [ other.to ] ) )
				return false;

	}

	return true;

}

bool animation::webs_move ( web& of, int32_t which, stock::vector2 at ) {

	if ( which < 0 || which >= of.points.count ( ) || !( at.x >= 0.0f && at.x <= 1.0f && at.y >= 0.0f && at.y <= 1.0f ) )
		return false;

	stock::vector2 before = of.points [ which ];

	of.points [ which ] = at;

	if ( !webs_fits ( of, which ) ) {

		of.points [ which ] = before;

		return false;

	}

	webs_relax ( of );

	return true;

}

void animation::webs_chain ( stock::list < web_side >& around, stock::list < int32_t >& out, bool& closed ) {

	int32_t first = 0;

	out.clear ( );
	closed = true;

	for ( int32_t i = 0; i < around.count ( ) && closed; i++ ) {

		bool led = false;

		for ( const web_side& other : around )
			led = led || other.to == around [ i ].from;

		if ( led )
			continue;

		first = i;
		closed = false;

	}

	int32_t start = around [ first ].from;
	int32_t next = start;

	out.push ( start );

	for ( bool found = true; found; ) {

		found = false;

		for ( int32_t i = 0; i < around.count ( ) && !found; i++ ) {

			if ( around [ i ].from != next )
				continue;

			next = around [ i ].to;
			around.remove ( i );
			found = true;

		}

		if ( found && next == start )
			return;

		if ( found )
			out.push ( next );

	}

}

bool animation::webs_ear ( const web& of, const stock::list < int32_t >& chain, int32_t at, bool closed ) {

	int32_t count = chain.count ( );
	int32_t from = chain [ ( at + count - 1 ) % count ];
	int32_t to = chain [ ( at + 1 ) % count ];
	stock::vector2 a = of.points [ from ];
	stock::vector2 b = of.points [ chain [ at ] ];
	stock::vector2 c = of.points [ to ];

	if ( !( webs_turn ( a, b, c ) > WEBS_LEAST ) )
		return false;

	for ( int32_t other : chain ) {

		stock::vector2 p = of.points [ other ];

		if ( other != from && other != to && other != chain [ at ] && webs_turn ( a, b, p ) >= 0.0 && webs_turn ( b, c, p ) >= 0.0 && webs_turn ( c, a, p ) >= 0.0 )
			return false;

	}

	if ( closed )
		return true;

	stock::list < web_side > sides;

	webs_sides ( of, sides );

	for ( const web_side& side : sides ) {

		stock::vector2 p = of.points [ side.from ];
		stock::vector2 q = of.points [ side.to ];

		if ( side.from != from && side.to != from && side.from != to && side.to != to && webs_cross ( a, c, p, q ) )
			return false;

		if ( side.from != from && side.from != to && side.from != chain [ at ] && webs_turn ( a, b, p ) >= 0.0 && webs_turn ( b, c, p ) >= 0.0 && webs_turn ( c, a, p ) >= 0.0 )
			return false;

	}

	return true;

}

void animation::webs_clip ( web& of, stock::list < int32_t >& chain, bool closed ) {

	for ( bool cut = true; cut && chain.count ( ) >= 3; ) {

		int32_t count = chain.count ( );

		cut = false;

		for ( int32_t i = closed ? 0 : 1; i < ( closed ? count : count - 1 ) && !cut; i++ ) {

			if ( !webs_ear ( of, chain, i, closed ) )
				continue;

			const int32_t made [ 3 ] = { chain [ ( i + count - 1 ) % count ], chain [ i ], chain [ ( i + 1 ) % count ] };

			of.corners.add ( made, 3 );
			chain.remove ( i );
			cut = true;

		}

		if ( closed && cut && chain.count ( ) == 2 )
			chain.clear ( );

	}

}

void animation::webs_tidy ( web& of, stock::list < int32_t >& kept ) {

	stock::list < int32_t > places;
	stock::list < stock::vector2 > points;

	kept.clear ( );
	places.fill ( of.points.count ( ), -1 );

	for ( int32_t corner : of.corners )
		places [ corner ] = 0;

	for ( int32_t i = 0; i < places.count ( ); i++ ) {

		if ( places [ i ] < 0 )
			continue;

		places [ i ] = kept.count ( );
		kept.push ( i );
		points.push ( of.points [ i ] );

	}

	for ( int32_t& corner : of.corners )
		corner = places [ corner ];

	of.points = stock::move ( points );

}

bool animation::webs_remove ( web& of, int32_t which, stock::list < int32_t >& kept, stock::text& why ) {

	stock::list < web_side > around;
	web made;

	if ( which < 0 || which >= of.points.count ( ) ) {

		why = stock::writer ( ).add ( "the mesh has no point " ).number ( which ).take ( );

		return false;

	}

	made.points = of.points;
	made.stretch = of.stretch;

	for ( int32_t t = 0; t + 2 < of.corners.count ( ); t += 3 ) {

		int32_t at = 0;

		while ( at < 3 && of.corners [ t + at ] != which )
			at++;

		if ( at == 3 ) {

			made.corners.add ( of.corners.data ( ) + t, 3 );

			continue;

		}

		web_side side;

		side.from = of.corners [ t + ( at + 1 ) % 3 ];
		side.to = of.corners [ t + ( at + 2 ) % 3 ];
		around.push ( side );

	}

	while ( !around.empty ( ) ) {

		stock::list < int32_t > chain;
		bool closed = false;

		webs_chain ( around, chain, closed );
		webs_clip ( made, chain, closed );

		if ( closed && !chain.empty ( ) ) {

			why = stock::text ( "the mesh cannot close over that point" );

			return false;

		}

	}

	if ( made.corners.empty ( ) ) {

		why = stock::text ( "a mesh keeps at least one triangle" );

		return false;

	}

	webs_relax ( made );
	webs_tidy ( made, kept );
	of = stock::move ( made );

	return true;

}

bool animation::webs_flips ( const web& of, int32_t a, int32_t b, int32_t c, int32_t d ) {

	stock::vector2 pa = of.points [ a ];
	stock::vector2 pb = of.points [ b ];
	stock::vector2 pc = of.points [ c ];
	stock::vector2 pd = of.points [ d ];

	if ( !( webs_turn ( pa, pd, pc ) > WEBS_LEAST ) || !( webs_turn ( pd, pb, pc ) > WEBS_LEAST ) )
		return false;

	double wide = static_cast < double > ( of.stretch );
	double ax = ( static_cast < double > ( pa.x ) - static_cast < double > ( pd.x ) ) * wide;
	double ay = static_cast < double > ( pa.y ) - static_cast < double > ( pd.y );
	double bx = ( static_cast < double > ( pb.x ) - static_cast < double > ( pd.x ) ) * wide;
	double by = static_cast < double > ( pb.y ) - static_cast < double > ( pd.y );
	double cx = ( static_cast < double > ( pc.x ) - static_cast < double > ( pd.x ) ) * wide;
	double cy = static_cast < double > ( pc.y ) - static_cast < double > ( pd.y );
	double aa = ax * ax + ay * ay;
	double bb = bx * bx + by * by;
	double cc = cx * cx + cy * cy;
	double inside = aa * ( bx * cy - by * cx ) - bb * ( ax * cy - ay * cx ) + cc * ( ax * by - ay * bx );

	return inside > ( aa + bb + cc ) * 1.0e-9;

}

void animation::webs_relax ( web& of ) {

	bool any = true;

	for ( int32_t pass = 0; any && pass < WEBS_PASSES_MOST; pass++ ) {

		stock::table < uint64_t, int32_t > known;
		stock::list < uint8_t > touched;

		any = false;
		touched.fill ( of.corners.count ( ) / 3, 0 );

		for ( int32_t i = 0; i < of.corners.count ( ); i++ )
			known.set ( webs_key ( of.corners [ i ], of.corners [ i / 3 * 3 + ( i + 1 ) % 3 ] ), i );

		for ( int32_t i = 0; i < of.corners.count ( ); i++ ) {

			int32_t base = i / 3 * 3;

			if ( touched [ base / 3 ] )
				continue;

			int32_t a = of.corners [ i ];
			int32_t b = of.corners [ base + ( i + 1 ) % 3 ];
			int32_t c = of.corners [ base + ( i + 2 ) % 3 ];
			const int32_t* beyond = a < b ? known.find ( webs_key ( b, a ) ) : nullptr;

			if ( !beyond || touched [ *beyond / 3 ] )
				continue;

			int32_t other = *beyond / 3 * 3;
			int32_t d = of.corners [ other + ( *beyond + 2 ) % 3 ];

			if ( !webs_flips ( of, a, b, c, d ) )
				continue;

			const int32_t mine [ 3 ] = { a, d, c };
			const int32_t theirs [ 3 ] = { d, b, c };

			for ( int32_t k = 0; k < 3; k++ ) {

				of.corners [ base + k ] = mine [ k ];
				of.corners [ other + k ] = theirs [ k ];

			}

			touched [ base / 3 ] = 1;
			touched [ other / 3 ] = 1;
			any = true;

		}

	}

}

void animation::webs_grid ( uint32_t columns, uint32_t rows, web& out ) {

	int32_t across = static_cast < int32_t > ( columns ) + 1;
	int32_t up = static_cast < int32_t > ( rows ) + 1;

	out.points.clear ( );
	out.corners.clear ( );

	for ( int32_t i = 0; i < across * up; i++ )
		out.points.push ( { static_cast < float > ( i % across ) / static_cast < float > ( columns ), static_cast < float > ( i / across ) / static_cast < float > ( rows ) } );

	for ( int32_t i = 0; i < across * ( up - 1 ); i++ ) {

		const int32_t made [ 6 ] = { i, i + 1, i + across + 1, i, i + across + 1, i + across };

		if ( i % across != across - 1 )
			out.corners.add ( made, 6 );

	}

}

void animation::webs_carry ( const web& from, const stock::list < web_side >& sides, stock::vector2 at, web_share& out ) {

	double nearest = 0.0;
	bool any = false;

	if ( webs_find ( from, at, out ) >= 0 )
		return;

	for ( const web_side& side : sides ) {

		stock::vector2 a = from.points [ side.from ];
		stock::vector2 b = from.points [ side.to ];
		double wide = static_cast < double > ( ( b.x - a.x ) * from.stretch );
		double high = static_cast < double > ( b.y - a.y );
		double across = static_cast < double > ( ( at.x - a.x ) * from.stretch );
		double up = static_cast < double > ( at.y - a.y );
		double along = stock::clamp ( ( across * wide + up * high ) / stock::max ( wide * wide + high * high, 1.0e-20 ), 0.0, 1.0 );
		double far = ( across - wide * along ) * ( across - wide * along ) + ( up - high * along ) * ( up - high * along );

		if ( any && far >= nearest )
			continue;

		any = true;
		nearest = far;
		out = web_share ( );
		out.from [ 0 ] = side.from;
		out.from [ 1 ] = side.to;
		out.from [ 2 ] = side.from;
		out.part [ 0 ] = static_cast < float > ( 1.0 - along );
		out.part [ 1 ] = static_cast < float > ( along );

	}

}

void animation::webs_encode ( const web& of, stock::list < uint8_t >& out ) {

	uint16_t counts [ 2 ] = { static_cast < uint16_t > ( of.points.count ( ) ), static_cast < uint16_t > ( of.corners.count ( ) / 3 ) };

	out.clear ( );
	out.add ( reinterpret_cast < const uint8_t* > ( counts ), WEBS_HEAD_BYTES );
	out.add ( reinterpret_cast < const uint8_t* > ( of.points.data ( ) ), of.points.count ( ) * WEBS_POINT_BYTES );

	for ( int32_t corner : of.corners ) {

		out.push ( static_cast < uint8_t > ( corner & 255 ) );
		out.push ( static_cast < uint8_t > ( corner >> 8 & 255 ) );

	}

}

bool animation::webs_decode ( const uint8_t* bytes, int32_t size, web& out, stock::text& why ) {

	uint16_t counts [ 2 ] = { };

	out.points.clear ( );
	out.corners.clear ( );

	if ( size >= WEBS_HEAD_BYTES )
		stock::bytes_copy ( counts, bytes, WEBS_HEAD_BYTES );

	int32_t points = counts [ 0 ];
	int32_t corners = counts [ 1 ] * 3;

	if ( points < 3 || points > WEBS_POINTS_MOST || corners < 3 || corners > WEBS_CORNERS_MOST ) {

		why = stock::writer ( ).add ( "a mesh has 3 to " ).number ( WEBS_POINTS_MOST ).add ( " points and 1 to " ).number ( WEBS_CORNERS_MOST / 3 ).add ( " triangles, this one has " ).number ( points ).add ( " and " ).number ( corners / 3 ).take ( );

		return false;

	}

	int32_t wanted = WEBS_HEAD_BYTES + points * WEBS_POINT_BYTES + corners * WEBS_CORNER_BYTES;

	if ( size != wanted ) {

		why = stock::writer ( ).add ( "the mesh holds " ).number ( size ).add ( " bytes, but " ).number ( points ).add ( " points and " ).number ( corners / 3 ).add ( " triangles need " ).number ( wanted ).take ( );

		return false;

	}

	out.points.fill ( points, stock::vector2 ( ) );
	stock::bytes_copy ( out.points.data ( ), bytes + WEBS_HEAD_BYTES, points * WEBS_POINT_BYTES );

	const uint8_t* at = bytes + WEBS_HEAD_BYTES + points * WEBS_POINT_BYTES;

	for ( int32_t i = 0; i < corners; i++ )
		out.corners.push ( at [ i * 2 ] | at [ i * 2 + 1 ] << 8 );

	return webs_whole ( out, why );

}

void animation::webs_around ( const web& of, int32_t which, stock::list < int32_t >& out ) {

	out.clear ( );

	for ( int32_t t = 0; t + 2 < of.corners.count ( ); t += 3 ) {

		if ( of.corners [ t ] != which && of.corners [ t + 1 ] != which && of.corners [ t + 2 ] != which )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			if ( of.corners [ t + k ] != which && !out.has ( of.corners [ t + k ] ) )
				out.push ( of.corners [ t + k ] );

	}

}