#include "models/mtlx/patterns/patterns.h"
#include "models/mtlx/picturing/picturing.h"

models::mtlx_value models::mtlx_ramps ( const mtlx_call& at ) {

	mtlx_weave& weave = at.weave;
	bool across = at.of.kind.ends ( "lr" );
	mtlx_value uv = mtlx_in ( at, "texcoord", mtlx_uv ( ) );
	mtlx_value share = mtlx_part ( weave, uv, across ? 0 : 1 );

	if ( mtlx_kind_is ( at, "ramp4" ) ) {

		mtlx_value right = mtlx_hold ( weave, mtlx_part ( weave, uv, 0 ), mtlx_number ( 0.0f ), mtlx_number ( 1.0f ) );
		mtlx_value up = mtlx_hold ( weave, share, mtlx_number ( 0.0f ), mtlx_number ( 1.0f ) );
		mtlx_value top = mtlx_in ( at, "valuetl" );
		mtlx_value bottom = mtlx_in ( at, "valuebl" );

		top = mtlx_mix ( weave, top, mtlx_in ( at, "valuetr" ), right );
		bottom = mtlx_mix ( weave, bottom, mtlx_in ( at, "valuebr" ), right );

		return mtlx_mix ( weave, bottom, top, up );

	}

	if ( at.of.kind.starts ( "split" ) )
		share = mtlx_do ( weave, mtlx_math::ABOVE, share, mtlx_in ( at, "center", 0.5f ) );
	else
		share = mtlx_hold ( weave, share, mtlx_number ( 0.0f ), mtlx_number ( 1.0f ) );

	mtlx_value first = mtlx_in ( at, across ? "valuel" : "valueb" );

	return mtlx_mix ( weave, first, mtlx_in ( at, across ? "valuer" : "valuet" ), share );

}

models::mtlx_value models::mtlx_checks ( const mtlx_call& at ) {

	mtlx_weave& weave = at.weave;
	mtlx_value uv = mtlx_do ( weave, mtlx_math::TIMES, mtlx_in ( at, "texcoord", mtlx_uv ( ) ), mtlx_in ( at, "uvtiling", 8.0f ) );
	mtlx_value whole = mtlx_do ( weave, mtlx_math::WHOLE, mtlx_do ( weave, mtlx_math::TAKE, uv, mtlx_in ( at, "uvoffset" ) ) );
	mtlx_value sum = mtlx_do ( weave, mtlx_math::ADD, mtlx_part ( weave, whole, 0 ), mtlx_part ( weave, whole, 1 ) );
	mtlx_value odd = mtlx_do ( weave, mtlx_math::TIMES, mtlx_do ( weave, mtlx_math::LEFT, mtlx_do ( weave, mtlx_math::TIMES, sum, mtlx_number ( 0.5f ) ) ), mtlx_number ( 2.0f ) );
	mtlx_value first = mtlx_in ( at, "color2", mtlx_numbers ( 0.0f, 0.0f, 0.0f ) );

	return mtlx_mix ( weave, first, mtlx_in ( at, "color1", mtlx_numbers ( 1.0f, 1.0f, 1.0f ) ), odd );

}

models::mtlx_value models::mtlx_noise ( mtlx_weave& weave, const mtlx_value& place, const mtlx_value& detail ) {

	wire_node node;

	node.kind = stock::text ( "noise" );
	mtlx_give ( weave, node, "place", place );
	mtlx_give ( weave, node, "detail", detail );

	return mtlx_emit ( weave, node, "noise", 1 );

}

models::mtlx_value models::mtlx_chance ( mtlx_weave& weave, const mtlx_value& place ) {

	mtlx_value mixed = mtlx_dot ( weave, mtlx_do ( weave, mtlx_math::WHOLE, place ), mtlx_numbers ( 2.0620079f, 12.4537058f, 6.0063719f ) );

	return mtlx_do ( weave, mtlx_math::LEFT, mtlx_do ( weave, mtlx_math::TIMES, mtlx_do ( weave, mtlx_math::SINE, mixed ), mtlx_number ( 437.5453f ) ) );

}

models::mtlx_value models::mtlx_cells ( mtlx_weave& weave, const mtlx_value& place, bool solid ) {

	wire_node node;

	node.kind = stock::text ( "cells" );
	mtlx_give ( weave, node, "place", place );

	return mtlx_emit ( weave, node, solid ? "each" : "middle", 1 );

}

models::mtlx_value models::mtlx_noises ( const mtlx_call& at ) {

	mtlx_weave& weave = at.weave;
	bool flat = at.of.kind.ends ( "2d" );
	bool chosen = at.of.kind.starts ( "unified" );
	mtlx_value place;
	mtlx_value made;

	mtlx_note ( weave, "the pattern of ", at.of.name, " is drawn with Lathe's own noise, so its spots lie elsewhere" );

	if ( flat ) {

		place = mtlx_in ( at, "texcoord", mtlx_uv ( ) );

	} else {

		wire_node node;

		node.kind = stock::text ( "place" );
		place = mtlx_in ( at, "position", mtlx_emit ( weave, node, "world", 3 ) );

	}

	if ( chosen )
		place = mtlx_do ( weave, mtlx_math::ADD, mtlx_do ( weave, mtlx_math::TIMES, place, mtlx_in ( at, "freq", 1.0f ) ), mtlx_in ( at, "offset" ) );

	place = mtlx_sized ( weave, place, 3 );

	if ( chosen ) {

		mtlx_value type = mtlx_in ( at, "type" );
		mtlx_value least = mtlx_in ( at, "outmin" );
		mtlx_value most = mtlx_in ( at, "outmax", 1.0f );
		bool solid = !mtlx_is_number ( mtlx_in ( at, "style" ), 0.0f );

		if ( mtlx_is_number ( type, 1.0f ) )
			made = mtlx_chance ( weave, place );
		else if ( mtlx_is_number ( type, 2.0f ) )
			made = mtlx_cells ( weave, place, solid );
		else
			made = mtlx_noise ( weave, place, mtlx_is_number ( type, 3.0f ) ? mtlx_in ( at, "octaves", 3.0f ) : mtlx_number ( 1.0f ) );

		return mtlx_mix ( weave, least, most, made );

	}

	if ( at.of.kind.starts ( "cell" ) ) {

		made = mtlx_chance ( weave, place );

	} else if ( at.of.kind.starts ( "worley" ) ) {

		made = mtlx_cells ( weave, place, !mtlx_is_number ( mtlx_in ( at, "style" ), 0.0f ) );

	} else {

		bool deep = at.of.kind.starts ( "fractal" );

		made = mtlx_noise ( weave, place, deep ? mtlx_in ( at, "octaves", 3.0f ) : mtlx_number ( 1.0f ) );
		made = mtlx_do ( weave, mtlx_math::TAKE, mtlx_do ( weave, mtlx_math::TIMES, made, mtlx_number ( 2.0f ) ), mtlx_number ( 1.0f ) );
		made = mtlx_do ( weave, mtlx_math::TIMES, made, mtlx_in ( at, "amplitude", 1.0f ) );

		if ( !deep )
			made = mtlx_do ( weave, mtlx_math::ADD, made, mtlx_in ( at, "pivot" ) );

	}

	return mtlx_sized ( weave, made, mtlx_width ( at.of.type ) );

}