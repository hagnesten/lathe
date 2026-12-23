#include "models/mtlx/picturing/picturing.h"
#include "models/mtlx/arithmetic/arithmetic.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

models::mtlx_value models::mtlx_uv ( ) {

	mtlx_value made = mtlx_pair ( 1.0f, 1.0f );

	made.placed = true;
	made.numbers [ 3 ] = 0.0f;

	return made;

}

models::mtlx_value models::mtlx_placed ( mtlx_weave& weave, const mtlx_value& of, const mtlx_value& pivot, const mtlx_value& scale, const mtlx_value& degrees, const mtlx_value& offset, bool offset_first ) {

	mtlx_value made = mtlx_do ( weave, mtlx_math::TAKE, of, pivot );

	if ( offset_first )
		made = mtlx_do ( weave, mtlx_math::OVER, mtlx_turned ( weave, mtlx_do ( weave, mtlx_math::TAKE, made, offset ), degrees ), scale );
	else
		made = mtlx_do ( weave, mtlx_math::TAKE, mtlx_turned ( weave, mtlx_do ( weave, mtlx_math::OVER, made, scale ), degrees ), offset );

	return mtlx_do ( weave, mtlx_math::ADD, made, pivot );

}

void models::mtlx_uv_give ( mtlx_weave& weave, wire_node& node, const mtlx_value& uv ) {

	mtlx_value made = uv;

	if ( uv.placed ) {

		float shift [ 2 ] = { uv.numbers [ 2 ], 1.0f - uv.numbers [ 1 ] - uv.numbers [ 3 ] };

		for ( float& one : shift )
			if ( stock::abs ( one - stock::round ( one ) ) < 0.00001f )
				one = 0.0f;

		if ( uv.numbers [ 0 ] == 1.0f && uv.numbers [ 1 ] == 1.0f && shift [ 0 ] == 0.0f && shift [ 1 ] == 0.0f )
			return;

		wire_node move;

		move.kind = stock::text ( "move" );
		mtlx_give ( weave, move, "repeat", mtlx_pair ( uv.numbers [ 0 ], uv.numbers [ 1 ] ) );
		mtlx_give ( weave, move, "shift", mtlx_pair ( shift [ 0 ], shift [ 1 ] ) );
		made = mtlx_emit ( weave, move, "uv", 2 );

	} else {

		wire_node move;

		move.kind = stock::text ( "move" );
		mtlx_give ( weave, move, "uv", uv );
		mtlx_give ( weave, move, "repeat", mtlx_pair ( 1.0f, -1.0f ) );
		mtlx_give ( weave, move, "shift", mtlx_pair ( 0.0f, 1.0f ) );
		made = mtlx_emit ( weave, move, "uv", 2 );

	}

	mtlx_give ( weave, node, "uv", made );

}

models::mtlx_value models::mtlx_picture_value ( mtlx_weave& weave, const stock::text& path, const mtlx_value& uv, bool curved, int32_t count ) {

	wire_node node;

	node.kind = stock::text ( curved ? "picture" : "data" );
	mtlx_uv_give ( weave, node, uv );
	mtlx_say ( node, "picture", path );

	if ( weave.pictures.find ( path ) < 0 )
		weave.pictures.push ( path );

	return mtlx_emit ( weave, node, count == 1 ? "red" : curved ? "color" : "all", count );

}

models::mtlx_value models::mtlx_picture ( const mtlx_call& at ) {

	mtlx_weave& weave = at.weave;
	bool scene = mtlx_kind_is ( at, "UsdUVTexture" );
	bool tiled = mtlx_kind_is ( at, "tiledimage" ) || mtlx_kind_is ( at, "hextiledimage" );
	bool shared = at.of.kind.starts ( "gltf_" );
	bool colored = mtlx_kind_is ( at, "gltf_colorimage" );
	int32_t count = scene || colored ? 4 : mtlx_width ( at.of.type );
	mtlx_input file = mtlx_settle ( weave, at.frame, at.of, "file" );
	mtlx_input edges = mtlx_settle ( weave, at.frame, at.of, scene ? "wrapS" : "uaddressmode" );
	mtlx_value uv = mtlx_in ( at, scene ? "st" : "texcoord", mtlx_uv ( ) );
	mtlx_value made;

	if ( file.value.empty ( ) ) {

		mtlx_note ( weave, "the picture node ", at.of.name, " names no file" );
		made = mtlx_sized ( weave, mtlx_in ( at, scene ? "fallback" : "default" ), count );

	} else {

		if ( edges.value == "clamp" )
			weave.clamped = true;
		else if ( edges.value == "mirror" || edges.value == "constant" || edges.value == "black" )
			mtlx_note ( weave, "", stock::text ( edges.value ), " edges of pictures repeat instead" );

		if ( tiled ) {

			uv = mtlx_do ( weave, mtlx_math::TAKE, mtlx_do ( weave, mtlx_math::TIMES, uv, mtlx_in ( at, "uvtiling", 1.0f ) ), mtlx_in ( at, "uvoffset" ) );
			uv = mtlx_do ( weave, mtlx_math::TIMES, mtlx_do ( weave, mtlx_math::OVER, uv, mtlx_in ( at, "realworldimagesize", 1.0f ) ), mtlx_in ( at, "realworldtilesize", 1.0f ) );

		} else if ( shared ) {

			mtlx_value scale = mtlx_do ( weave, mtlx_math::OVER, mtlx_number ( 1.0f ), mtlx_in ( at, "scale", 1.0f ) );
			mtlx_value degrees = mtlx_do ( weave, mtlx_math::TIMES, mtlx_in ( at, "rotate" ), mtlx_number ( -1.0f ) );
			mtlx_value offset = mtlx_do ( weave, mtlx_math::TIMES, mtlx_in ( at, "offset" ), mtlx_pair ( -1.0f, 1.0f ) );
			mtlx_value order = mtlx_in ( at, "operationorder", count == 4 && !colored ? 1.0f : 0.0f );

			uv = mtlx_placed ( weave, uv, mtlx_in ( at, "pivot", mtlx_pair ( 0.0f, 1.0f ) ), scale, degrees, offset, !colored && !mtlx_is_number ( order, 0.0f ) );

		}

		bool curved = ( file.type.empty ( ) || count >= 3 ) && !at.of.type.starts ( "vector" ) && mtlx_curved ( file.space );

		made = mtlx_picture_value ( weave, file.value, uv, curved, count );

		if ( count >= 3 && !at.of.type.starts ( "vector" ) )
			made = mtlx_colored ( weave, made, file.space, true );

	}

	if ( scene )
		made = mtlx_do ( weave, mtlx_math::ADD, mtlx_do ( weave, mtlx_math::TIMES, made, mtlx_in ( at, "scale", 1.0f ) ), mtlx_in ( at, "bias" ) );

	if ( colored )
		made = mtlx_do ( weave, mtlx_math::TIMES, mtlx_do ( weave, mtlx_math::TIMES, made, mtlx_in ( at, "color", 1.0f ) ), mtlx_in ( at, "geomcolor", 1.0f ) );

	if ( mtlx_kind_is ( at, "gltf_image" ) )
		made = mtlx_do ( weave, mtlx_math::TIMES, made, mtlx_in ( at, "factor", 1.0f ) );

	if ( mtlx_kind_is ( at, "gltf_normalmap" ) )
		return mtlx_bumped ( weave, made, mtlx_number ( 1.0f ) );

	if ( !scene && !colored )
		return made;

	if ( at.output == "outcolor" || at.output == "rgb" )
		return mtlx_sized ( weave, made, 3 );

	if ( at.output == "outa" )
		return mtlx_part ( weave, made, 3 );

	return at.output.size ( ) == 1 ? mtlx_swizzle ( weave, made, at.output ) : made;

}

models::mtlx_value models::mtlx_bumps ( const mtlx_call& at ) {

	mtlx_value of = mtlx_in ( at, "in", mtlx_numbers ( 0.5f, 0.5f, 1.0f ) );

	return mtlx_bumped ( at.weave, of, mtlx_in ( at, "scale", 1.0f ) );

}

models::mtlx_value models::mtlx_bumped ( mtlx_weave& weave, const mtlx_value& of, const mtlx_value& strength ) {

	const wire_node* from = of.fixed ? nullptr : wires_find ( weave.graph, of.node );
	mtlx_value made;

	if ( from && ( from->kind == "data" || from->kind == "picture" ) && ( of.output == "all" || of.output == "color" ) && strength.count == 1 ) {

		wire_node node;
		const wire_part* uv = wires_part ( *from, "uv" );

		node.kind = stock::text ( "bumps" );

		if ( uv )
			wires_put ( node, *uv );

		wires_put ( node, *wires_part ( *from, "picture" ) );

		if ( !mtlx_is_number ( strength, 1.0f ) )
			mtlx_give ( weave, node, "strength", strength );

		made = mtlx_emit ( weave, node, "bump", 3 );
		made.bump = true;

		return made;

	}

	mtlx_value parts [ 3 ] = { mtlx_part ( weave, strength, 0 ), mtlx_part ( weave, strength, 1 ), mtlx_number ( 1.0f ) };
	mtlx_value lean = mtlx_do ( weave, mtlx_math::TAKE, mtlx_do ( weave, mtlx_math::TIMES, mtlx_sized ( weave, of, 3 ), mtlx_number ( 2.0f ) ), mtlx_number ( 1.0f ) );
	wire_node node;

	node.kind = stock::text ( "unit" );
	mtlx_give ( weave, node, "a", mtlx_do ( weave, mtlx_math::TIMES, lean, mtlx_join ( weave, parts, 3 ) ) );
	made = mtlx_emit ( weave, node, "unit", 3 );
	made.bump = true;

	return made;

}

models::mtlx_value models::mtlx_placing ( const mtlx_call& at ) {

	mtlx_weave& weave = at.weave;

	if ( mtlx_kind_is ( at, "UsdTransform2d" ) ) {

		mtlx_value of = mtlx_do ( weave, mtlx_math::TIMES, mtlx_in ( at, "in", mtlx_uv ( ) ), mtlx_in ( at, "scale", 1.0f ) );

		of = mtlx_turned ( weave, of, mtlx_do ( weave, mtlx_math::TIMES, mtlx_in ( at, "rotation" ), mtlx_number ( -1.0f ) ) );

		return mtlx_do ( weave, mtlx_math::ADD, of, mtlx_in ( at, "translation" ) );

	}

	mtlx_value of = mtlx_in ( at, "texcoord", mtlx_uv ( ) );
	mtlx_value pivot = mtlx_in ( at, "pivot" );
	mtlx_value scale = mtlx_in ( at, "scale", 1.0f );
	mtlx_value degrees = mtlx_in ( at, "rotate" );
	mtlx_value offset = mtlx_in ( at, "offset" );

	return mtlx_placed ( weave, of, pivot, scale, degrees, offset, !mtlx_is_number ( mtlx_in ( at, "operationorder" ), 0.0f ) );

}

models::mtlx_value models::mtlx_places ( const mtlx_call& at ) {

	mtlx_weave& weave = at.weave;
	wire_node node;

	if ( mtlx_kind_is ( at, "texcoord" ) || ( mtlx_kind_is ( at, "UsdPrimvarReader" ) && at.of.type == "vector2" ) ) {

		if ( !mtlx_is_number ( mtlx_in ( at, "index" ), 0.0f ) )
			mtlx_note ( weave, "only a mesh's first set of picture places is used, not the one of ", at.of.name );

		return mtlx_uv ( );

	}

	if ( mtlx_kind_is ( at, "UsdPrimvarReader" ) ) {

		mtlx_note ( weave, "a graph cannot read a mesh's own values, so ", at.of.name, " gives what it falls back to" );

		return mtlx_in ( at, "fallback" );

	}

	if ( mtlx_kind_is ( at, "geomcolor" ) ) {

		mtlx_note ( weave, "the colors of a mesh's points are white for ", at.of.name );

		return mtlx_sized ( weave, mtlx_number ( 1.0f ), mtlx_width ( at.of.type ) );

	}

	if ( mtlx_kind_is ( at, "time" ) ) {

		node.kind = stock::text ( "time" );

		return mtlx_emit ( weave, node, "seconds", 1 );

	}

	node.kind = stock::text ( "place" );

	if ( mtlx_kind_is ( at, "viewdirection" ) )
		return mtlx_do ( weave, mtlx_math::TIMES, mtlx_emit ( weave, node, "toward_eye", 3 ), mtlx_number ( -1.0f ) );

	if ( !( mtlx_settle ( weave, at.frame, at.of, "space" ).value == "world" ) )
		mtlx_note ( weave, "", at.of.name, " is measured in the scene, not on the object" );

	return mtlx_emit ( weave, node, mtlx_kind_is ( at, "normal" ) ? "normal" : "world", 3 );

}