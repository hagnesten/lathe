#include "physics/soft/tailoring/tailoring.h"
#include "physics/breaking/recipes/recipes.h"
#include "physics/soft/weaving/weaving.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"

bool physics::tailoring_read ( const char* from, stock::list < tailor_step >& out, stock::text& why ) {

	stock::text all ( from );

	out.clear ( );

	for ( int32_t at = 0; at < all.size ( ); ) {

		int32_t end = all.find ( ";", at );
		tailor_step step;

		if ( end < 0 )
			end = all.size ( );

		if ( out.count ( ) == TAILORING_STEPS_MOST ) {

			why = stock::text ( "there are more than 64 steps" );

			return false;

		}

		if ( !tailoring_read_step ( all.part ( at, end - at ), step, why ) || !tailoring_fits ( step, why ) )
			return false;

		out.push ( step );
		at = end + 1;

	}

	return true;

}

bool physics::tailoring_read_step ( const stock::text& from, tailor_step& out, stock::text& why ) {

	bool named = false;

	for ( int32_t at = 0; at < from.size ( ); ) {

		int32_t end = from.find ( " ", at );

		if ( end < 0 )
			end = from.size ( );

		stock::text word = from.part ( at, end - at );
		int32_t sign = word.find ( "=" );
		bool fine = word.empty ( );

		at = end + 1;

		for ( int32_t i = 0; !named && !fine && i < TAILORING_WAYS; i++ ) {

			if ( word != tailoring_ways [ i ] )
				continue;

			out.way = static_cast < tailor_way > ( i );
			named = true;
			fine = true;

		}

		if ( !fine && named && word == "rim" ) {

			out.rim = true;
			fine = true;

		}

		if ( !fine && named && sign > 0 )
			fine = tailoring_word ( word.part ( 0, sign ), word.part ( sign + 1, word.size ( ) - sign - 1 ), out );

		if ( fine )
			continue;

		why = stock::writer ( ).add ( "a step cannot be read at " ).add ( word ).take ( );

		return false;

	}

	if ( !named )
		why = stock::text ( "a step has no kind" );

	return named;

}

bool physics::tailoring_word ( const stock::text& name, const stock::text& value, tailor_step& out ) {

	auto number = [ & ] ( float& into ) {

		stock::scanned read = stock::scan_real ( value.get ( ), value.size ( ), into );

		return read.fine && read.used == value.size ( );

	};

	if ( name == "amount" )
		return number ( out.amount );

	if ( name == "fade" )
		return number ( out.fade );

	if ( name == "from" )
		return recipes_vector ( value, out.from );

	if ( name == "to" )
		return recipes_vector ( value, out.to );

	return name == "facing" && recipes_vector ( value, out.facing );

}

bool physics::tailoring_fits ( const tailor_step& step, stock::text& why ) {

	const char* wrong = nullptr;

	if ( !( step.from.x <= step.to.x && step.from.y <= step.to.y && step.from.z <= step.to.z ) )
		wrong = "a step ends before it starts";
	else if ( !( step.fade >= 0.0f && step.fade <= 1.0f ) )
		wrong = "the fade of a step is from 0 to 1";
	else if ( step.way == tailor_way::FINER && !( step.amount >= 1.0f && step.amount <= static_cast < float > ( TAILORING_FINER_MOST ) ) )
		wrong = "a model is made finer 1 to 4 times";
	else if ( tailoring_scales ( step.way ) && !( step.amount >= 1.0f / TAILORING_MOST && step.amount <= TAILORING_MOST ) )
		wrong = "the amount of a step is from 0.001 to 1000";

	if ( wrong )
		why = stock::text ( wrong );

	return !wrong;

}

bool physics::tailoring_suits ( const stock::list < tailor_step >& steps, bool cloth, bool model, stock::text& why ) {

	for ( const tailor_step& step : steps ) {

		const char* wrong = nullptr;

		if ( !cloth && ( step.rim || ( step.way != tailor_way::HOLD && step.way != tailor_way::FREE && step.way != tailor_way::FIRM && step.way != tailor_way::WEIGH ) ) )
			wrong = "a soft body takes the steps hold, free, firm and weigh, and has no rim";
		else if ( step.way == tailor_way::FINER && !model )
			wrong = "finer divides a model; a sheet has columns and rows";

		if ( !wrong )
			continue;

		why = stock::text ( wrong );

		return false;

	}

	return true;

}

stock::text physics::tailoring_write ( const stock::list < tailor_step >& steps ) {

	stock::writer out;

	for ( const tailor_step& step : steps ) {

		out.add ( out.empty ( ) ? "" : "; " );
		tailoring_write_step ( step, out );

	}

	return out.take ( );

}

void physics::tailoring_write_step ( const tailor_step& step, stock::writer& out ) {

	const tailor_step plain;

	out.add ( tailoring_ways [ static_cast < int32_t > ( step.way ) ] );

	if ( tailoring_scales ( step.way ) || step.way == tailor_way::FINER )
		recipes_write_value ( step.amount, out.add ( " amount=" ) );

	if ( step.way == tailor_way::FINER )
		return;

	if ( !( step.from == plain.from ) )
		recipes_write_vector ( "from", step.from, out );

	if ( !( step.to == plain.to ) )
		recipes_write_vector ( "to", step.to, out );

	if ( !( step.facing == plain.facing ) )
		recipes_write_vector ( "facing", step.facing, out );

	if ( step.fade > 0.0f )
		recipes_write_value ( step.fade, out.add ( " fade=" ) );

	if ( step.rim )
		out.add ( " rim" );

}

bool physics::tailoring_scales ( tailor_way way ) {

	return way == tailor_way::FIRM || way == tailor_way::BEND || way == tailor_way::WEIGH || way == tailor_way::STRONG;

}

stock::vector3 physics::tailoring_inside ( const bounds& of, stock::vector3 at ) {

	stock::vector3 size = of.most - of.least;
	stock::vector3 inside = at - of.least;

	return { size.x > FRAMES_TINY ? inside.x / size.x : TAILORING_HALF, size.y > FRAMES_TINY ? inside.y / size.y : TAILORING_HALF, size.z > FRAMES_TINY ? inside.z / size.z : TAILORING_HALF };

}

float physics::tailoring_share ( const tailor_step& step, stock::vector3 inside, stock::vector3 normal, bool rim ) {

	const float at [ 3 ] = { inside.x, inside.y, inside.z };
	const float from [ 3 ] = { step.from.x, step.from.y, step.from.z };
	const float to [ 3 ] = { step.to.x, step.to.y, step.to.z };
	float away = 0.0f;
	float length = stock::length ( step.facing );

	if ( step.rim && !rim )
		return 0.0f;

	if ( length > FRAMES_TINY && stock::dot ( normal, step.facing ) < length * TAILORING_FACING )
		return 0.0f;

	for ( int32_t axis = 0; axis < 3; axis++ )
		away = stock::max ( away, stock::max ( from [ axis ] - at [ axis ], at [ axis ] - to [ axis ] ) );

	if ( away <= TAILORING_NEAR )
		return 1.0f;

	return step.fade > 0.0f ? stock::max ( 1.0f - away / step.fade, 0.0f ) : 0.0f;

}

void physics::tailoring_rim ( const soft_form& of, stock::list < uint8_t >& out ) {

	stock::list < weaving_edge > edges;

	weaving_edges ( of, edges );
	out.clear ( );
	out.resize ( of.rest.count ( ) );

	for ( const weaving_edge& edge : edges )
		if ( edge.far [ 1 ] < 0 )
			for ( int32_t point : edge.ends )
				out [ point ] = 1;

}

void physics::tailoring_normals ( const soft_form& of, stock::list < stock::vector3 >& out ) {

	out.clear ( );
	out.resize ( of.rest.count ( ) );

	for ( const soft_face& face : of.faces ) {

		stock::vector3 a = of.rest [ face.points [ 0 ] ];
		stock::vector3 across = stock::cross ( of.rest [ face.points [ 1 ] ] - a, of.rest [ face.points [ 2 ] ] - a );

		for ( int32_t point : face.points )
			out [ point ] = out [ point ] + across;

	}

	for ( stock::vector3& one : out ) {

		float length = stock::length ( one );

		one = length > 0.0f ? one / length : stock::vector3 ( );

	}

}

void physics::tailoring_measure ( const soft_form& of, tailor_base& out ) {

	out.box = bounds ( );

	for ( stock::vector3 point : of.rest )
		out.box = bounds_add ( out.box, point );

	tailoring_rim ( of, out.rims );
	tailoring_normals ( of, out.normals );

}

float physics::tailoring_reach ( const tailor_step& step, const tailor_base& base, const soft_form& of, int32_t point ) {

	return tailoring_share ( step, tailoring_inside ( base.box, of.rest [ point ] ), base.normals [ point ], base.rims [ point ] != 0 );

}

void physics::tailoring_apply ( const stock::list < tailor_step >& steps, soft_form& of ) {

	stock::list < uint8_t > gone;
	bool cuts = false;
	tailor_base base;

	of.treats.clear ( );
	of.anchored = false;

	if ( steps.empty ( ) || of.rest.empty ( ) )
		return;

	tailoring_measure ( of, base );
	of.treats.resize ( of.rest.count ( ) );
	gone.resize ( of.rest.count ( ) );

	for ( const tailor_step& step : steps ) {

		cuts = cuts || step.way == tailor_way::CUT;

		for ( int32_t i = 0; i < of.rest.count ( ); i++ ) {

			soft_treat& treat = of.treats [ i ];
			float share = tailoring_reach ( step, base, of, i );
			float scale = 1.0f + ( step.amount - 1.0f ) * share;

			if ( !( share > 0.0f ) )
				continue;

			if ( step.way == tailor_way::FIRM )
				treat.firm *= scale;

			if ( step.way == tailor_way::BEND )
				treat.bend *= scale;

			if ( step.way == tailor_way::WEIGH )
				treat.heavy *= scale;

			if ( step.way == tailor_way::STRONG )
				treat.strong *= scale;

			if ( share < TAILORING_HALF )
				continue;

			if ( step.way == tailor_way::HOLD )
				treat.held = soft_held::HELD;

			if ( step.way == tailor_way::FREE )
				treat.held = soft_held::FREED;

			if ( step.way == tailor_way::CUT )
				gone [ i ] = 1;

		}

	}

	for ( const soft_treat& treat : of.treats )
		of.anchored = of.anchored || treat.held == soft_held::HELD;

	if ( cuts && of.cells.empty ( ) )
		tailoring_cut ( gone, of );

}

void physics::tailoring_cut ( const stock::list < uint8_t >& gone, soft_form& of ) {

	int32_t kept = 0;

	for ( int32_t f = 0; f < of.faces.count ( ); f++ ) {

		const soft_face face = of.faces [ f ];

		if ( gone [ face.points [ 0 ] ] && gone [ face.points [ 1 ] ] && gone [ face.points [ 2 ] ] )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			of.look.corners [ kept * 3 + c ] = of.look.corners [ f * 3 + c ];

		of.faces [ kept++ ] = face;

	}

	of.faces.cut ( kept );
	of.look.corners.cut ( kept * 3 );

}

int32_t physics::tailoring_finer ( const stock::list < tailor_step >& steps ) {

	int32_t times = 0;

	for ( const tailor_step& step : steps )
		if ( step.way == tailor_way::FINER )
			times += stock::floor_to_int32 ( step.amount );

	return stock::min ( times, TAILORING_FINER_MOST );

}

void physics::tailoring_split ( stock::list < stock::vector3 >& points, stock::list < stock::vector2 >& pictures, stock::list < int32_t >& corners ) {

	stock::list < int32_t > made;
	bool pictured = pictures.count ( ) == points.count ( );

	made.reserve ( corners.count ( ) * 4 );

	for ( int32_t i = 0; i + 2 < corners.count ( ); i += 3 ) {

		const int32_t ends [ 3 ] = { corners [ i ], corners [ i + 1 ], corners [ i + 2 ] };
		int32_t first = points.count ( );

		for ( int32_t c = 0; c < 3; c++ ) {

			stock::vector3 middle = ( points [ ends [ c ] ] + points [ ends [ ( c + 1 ) % 3 ] ] ) * 0.5f;

			points.push ( middle );

			if ( !pictured )
				continue;

			stock::vector2 a = pictures [ ends [ c ] ];
			stock::vector2 b = pictures [ ends [ ( c + 1 ) % 3 ] ];

			pictures.push ( { ( a.x + b.x ) * 0.5f, ( a.y + b.y ) * 0.5f } );

		}

		const int32_t split [ 12 ] = { ends [ 0 ], first, first + 2, first, ends [ 1 ], first + 1, first + 2, first + 1, ends [ 2 ], first, first + 1, first + 2 };

		made.add ( split, 12 );

	}

	corners = stock::move ( made );

}