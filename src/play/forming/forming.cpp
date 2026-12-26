#include "play/forming/forming.h"
#include "physics/breaking/recipes/recipes.h"
#include "physics/liquid/skinning/skinning.h"
#include "physics/soft/squeezing/squeezing.h"
#include "animation/skeletal/shelf/shelf.h"
#include "models/lands/surveys/surveys.h"
#include "models/loading/loading.h"
#include "content/packs/mounting/mounting.h"
#include "image/decoding/decoding.h"
#include "physics/geometry/fields/fields.h"
#include "sdk/lathe/lathe.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"

constinit play::forming_hold play::forming_now;

uint32_t play::forming_version ( ) {

	return forming_now.version.load ( );

}

uint64_t play::forming_hash ( const char* path ) {

	stock::spin_hold held ( forming_now.guard );

	return forming_model_of ( path ).hash;

}

bool play::forming_find ( const char* path, stock::vector3 scale, const forming_want& want, forming_form& out ) {

	stock::spin_hold held ( forming_now.guard );
	const forming_model& model = forming_model_of ( path );

	out = forming_form ( );

	if ( model.failed )
		out.problem = model.problem;
	else
		forming_take ( model, scale, want, out );

	return out.problem.empty ( );

}

uint64_t play::forming_relief_hash ( const char* path ) {

	stock::spin_hold held ( forming_now.guard );

	return forming_relief_of ( path ).hash;

}

bool play::forming_find_heights ( const char* path, stock::vector3 size, forming_form& out ) {

	stock::spin_hold held ( forming_now.guard );
	const forming_relief& relief = forming_relief_of ( path );
	stock::list < forming_form >& forms = forming_now.open->forms;

	out = forming_form ( );
	out.hash = relief.hash;
	out.scale = size;
	out.want.kind = forming_kind::HEIGHTS;
	out.problem = relief.problem;

	if ( !out.problem.empty ( ) )
		return false;

	for ( const forming_form& one : forms ) {

		if ( one.hash != out.hash || one.scale != size || one.want != out.want )
			continue;

		out = one;

		return out.problem.empty ( );

	}

	forming_raise ( relief, out );
	forming_trim ( forms, [ ] ( const forming_form& one ) {

		return one.ground.holders ( ) > 1;

	} );
	forms.push ( out );

	return out.problem.empty ( );

}

const play::forming_relief& play::forming_relief_of ( const char* path ) {

	stock::text full = animation::shelf_path ( path );

	if ( !forming_now.open )
		forming_now.open = stock::create < forming_shelf > ( stock::memory_tag::ASSETS );

	for ( const stock::shared < forming_relief >& one : forming_now.open->reliefs )
		if ( one.get ( )->full == full )
			return *one.get ( );

	forming_relief made;

	made.full = full;
	forming_relief_read ( made );

	return *forming_now.open->reliefs.push ( stock::shared < forming_relief > ( stock::move ( made ), stock::memory_tag::ASSETS ) ).get ( );

}

stock::shared < play::forming_relief > play::forming_relief_share ( const char* path ) {

	stock::spin_hold held ( forming_now.guard );
	const forming_relief* wanted = &forming_relief_of ( path );

	for ( const stock::shared < forming_relief >& one : forming_now.open->reliefs )
		if ( one.get ( ) == wanted )
			return one;

	return stock::shared < forming_relief > ( );

}

void play::forming_relief_put ( const char* path, forming_relief&& made ) {

	stock::spin_hold held ( forming_now.guard );

	if ( !forming_now.open )
		forming_now.open = stock::create < forming_shelf > ( stock::memory_tag::ASSETS );

	stock::list < stock::shared < forming_relief > >& reliefs = forming_now.open->reliefs;
	int32_t at = reliefs.count ( );

	made.full = animation::shelf_path ( path );

	for ( int32_t i = 0; i < reliefs.count ( ); i++ )
		if ( reliefs [ i ].get ( )->full == made.full )
			at = i;

	if ( at == reliefs.count ( ) )
		reliefs.emplace ( );

	reliefs [ at ] = stock::shared < forming_relief > ( stock::move ( made ), stock::memory_tag::ASSETS );
	forming_now.version.add ( 1 );

}

void play::forming_relief_read ( forming_relief& made ) {

	stock::shared < models::land_survey > read;
	stock::text why;

	if ( !models::surveys_find ( made.full, read, why ) ) {

		made.problem = why;

		return;

	}

	made.columns = read.get ( )->columns;
	made.rows = read.get ( )->rows;
	made.heights = read.get ( )->heights;
	made.holes = read.get ( )->holes;

	forming_relief_mark ( made );

}

void play::forming_relief_seal ( forming_relief& made, const stock::list < uint8_t >& clear ) {

	int32_t side = made.columns + 1;
	bool holed = false;

	for ( uint8_t one : clear )
		holed = holed || one != 0;

	made.holes.clear ( );

	for ( int32_t cell = 0; holed && cell < made.columns * made.rows; cell++ ) {

		int32_t at = cell / made.columns * side + cell % made.columns;

		made.holes.push ( clear [ at ] | clear [ at + 1 ] | clear [ at + side ] | clear [ at + side + 1 ] );

	}

	forming_relief_mark ( made );

}

void play::forming_relief_mark ( forming_relief& made ) {

	made.hash = stock::hash_bytes ( &made.columns, 4 );
	made.hash = stock::hash_bytes ( made.heights.data ( ), static_cast < int64_t > ( made.heights.count ( ) ) * 4, made.hash );
	made.hash = stock::hash_bytes ( made.holes.data ( ), made.holes.count ( ), made.hash );

}

void play::forming_raise ( const forming_relief& from, forming_form& made ) {

	stock::list < float > heights;
	physics::field_definition field;
	physics::mesh ground;

	heights.reserve ( from.heights.count ( ) );

	for ( float height : from.heights )
		heights.push ( height * made.scale.y );

	field.columns = from.columns;
	field.rows = from.rows;
	field.cell = { made.scale.x / static_cast < float > ( from.columns ), made.scale.z / static_cast < float > ( from.rows ) };
	field.heights = heights.data ( );
	field.holes = from.holes.empty ( ) ? nullptr : from.holes.data ( );

	if ( physics::fields_build ( field, ground, made.problem ) )
		made.ground = stock::shared < physics::mesh > ( stock::move ( ground ), stock::memory_tag::ASSETS );

}

void play::forming_take ( const forming_model& from, stock::vector3 scale, const forming_want& want, forming_form& out ) {

	stock::list < forming_form >& forms = forming_now.open->forms;

	for ( const forming_form& one : forms ) {

		if ( one.hash == from.hash && one.scale == scale && one.want == want ) {

			out = one;

			return;

		}

	}

	out.hash = from.hash;
	out.scale = scale;
	out.want = want;

	if ( want.kind == forming_kind::PIECES )
		forming_split ( from, out );
	else
		forming_make ( from, out );

	forming_trim ( forms, [ ] ( const forming_form& one ) {

		return one.ground.holders ( ) > 1;

	} );

	forms.push ( out );

}

bool play::forming_find_cloth ( const char* path, const forming_weave& want, forming_cloth& out ) {

	stock::spin_hold held ( forming_now.guard );
	const forming_model* from = path [ 0 ] ? &forming_model_of ( path ) : nullptr;

	out = forming_cloth ( );
	out.model = from ? from->hash : 0;
	out.want = want;

	if ( from && from->failed ) {

		out.problem = from->problem;

		return false;

	}

	if ( !forming_now.open )
		forming_now.open = stock::create < forming_shelf > ( stock::memory_tag::ASSETS );

	if ( !forming_known_cloth ( out ) ) {

		if ( want.kind == soft_kind::CLOTH )
			forming_weave_cloth ( from, out );
		else if ( want.kind == soft_kind::HAIR )
			forming_grow_hair ( from, out );
		else
			forming_fill_body ( from, out );

		forming_keep_cloth ( out );

	}

	return out.problem.empty ( );

}

stock::shared < graphics::mesh_sheet > play::forming_find_pool ( const stock::list < stock::vector3 >& drops, float spacing ) {

	uint64_t hash = stock::hash_bytes ( drops.data ( ), drops.count ( ) * static_cast < int32_t > ( sizeof ( stock::vector3 ) ), stock::hash_bytes ( &spacing, sizeof ( spacing ) ) );
	stock::spin_hold held ( forming_now.guard );

	if ( !forming_now.open )
		forming_now.open = stock::create < forming_shelf > ( stock::memory_tag::ASSETS );

	stock::list < forming_pool >& pools = forming_now.open->pools;

	for ( const forming_pool& one : pools )
		if ( one.hash == hash )
			return one.sheet;

	graphics::mesh_sheet sheet;
	physics::skin skin;

	physics::skinning_build ( drops, spacing, skin );

	for ( int32_t i = 0; i < skin.points.count ( ); i++ ) {

		const float picture [ 2 ] = { };

		graphics::sheets_point ( sheet, &skin.points [ i ].x, &skin.normals [ i ].x, picture );

	}

	for ( int32_t corner : skin.corners )
		sheet.corners.push ( static_cast < uint32_t > ( corner ) );

	graphics::sheets_seal ( sheet );

	if ( pools.count ( ) == FORMING_POOLS_MOST )
		pools.remove ( 0 );

	return pools.push ( { hash, stock::shared < graphics::mesh_sheet > ( stock::move ( sheet ), stock::memory_tag::RENDER ) } ).sheet;

}

bool play::forming_find_shards ( const char* path, const forming_crack& want, forming_shards& out ) {

	stock::spin_hold held ( forming_now.guard );
	const forming_model* from = path [ 0 ] ? &forming_model_of ( path ) : nullptr;

	out = forming_shards ( );
	out.model = from ? from->hash : 0;
	out.want = want;

	if ( from && from->failed ) {

		out.problem = from->problem;

		return false;

	}

	if ( !forming_now.open )
		forming_now.open = stock::create < forming_shelf > ( stock::memory_tag::ASSETS );

	stock::list < forming_shards >& all = forming_now.open->shards;

	for ( const forming_shards& one : all ) {

		if ( one.model != out.model || !( one.want == want ) )
			continue;

		out = one;

		return out.problem.empty ( );

	}

	physics::fill_surface surface;
	physics::shard_set set;
	stock::list < physics::cut_step > steps;

	forming_crack_surface ( from, want, surface );

	if ( want.cuts.empty ( ) )
		physics::shards_build ( surface, want.rule, set, out.problem );
	else if ( physics::recipes_read ( want.cuts.get ( ), steps, out.problem ) )
		physics::cuts_build ( surface, steps, set, out.problem );

	out.set = stock::shared < physics::shard_set > ( stock::move ( set ), stock::memory_tag::ASSETS );
	forming_shard_sheet ( out );
	forming_trim ( all, [ ] ( const forming_shards& one ) {

		return one.set.holders ( ) > 1;

	} );
	all.push ( out );

	return out.problem.empty ( );

}

void play::forming_shard_sheet ( forming_shards& made ) {

	const stock::list < physics::shard_piece >& pieces = made.set.get ( )->pieces;
	graphics::mesh_sheet sheet;

	for ( const physics::shard_piece& piece : pieces )
		for ( const physics::shard_face& face : piece.faces )
			made.looks = stock::max ( made.looks, face.look + 1 );

	for ( int32_t look = 0; look <= made.looks; look++ ) {

		for ( const physics::shard_piece& piece : pieces ) {

			made.firsts.push ( sheet.corners.count ( ) );

			for ( const physics::shard_face& face : piece.faces ) {

				bool inside = face.side != SHARDS_OUTSIDE;

				if ( inside ? look != made.looks : look != face.look )
					continue;

				for ( const physics::shard_corner& corner : face.corners ) {

					sheet.corners.push ( static_cast < uint32_t > ( sheet.corners.count ( ) ) );
					graphics::sheets_point ( sheet, &corner.at.x, &corner.normal.x, &corner.picture.x );

				}

			}

		}

	}

	made.firsts.push ( sheet.corners.count ( ) );
	graphics::sheets_seal ( sheet );
	made.sheet = stock::shared < graphics::mesh_sheet > ( stock::move ( sheet ), stock::memory_tag::RENDER );

}

void play::forming_crack_surface ( const forming_model* from, const forming_crack& want, physics::fill_surface& out ) {

	physics::hull round;

	if ( from ) {

		for ( stock::vector3 point : from->points )
			out.points.push ( point * want.scale );

		out.pictures = from->pictures;
		out.corners = from->corners;
		out.looks = from->looks;

		return;

	}

	if ( want.shape == lathe::BROKEN_CUBE )
		return physics::filling_box ( want.scale, 1, out );

	if ( want.shape == lathe::BROKEN_SPHERE )
		return physics::filling_ball ( want.scale, FORMING_ROUND_SIDES / 4, out );

	if ( want.shape == lathe::BROKEN_CONE )
		physics::hulls_pyramid ( 0.5f, 1.0f, FORMING_ROUND_SIDES, round );
	else
		physics::hulls_prism ( 0.5f, 1.0f, FORMING_ROUND_SIDES, round );

	for ( stock::vector3 point : round.points )
		out.points.push ( point * want.scale );

	for ( const physics::hull_face& face : round.faces ) {

		int32_t first = round.edges [ face.edge ].origin;

		for ( int32_t edge = round.edges [ face.edge ].next; round.edges [ round.edges [ edge ].next ].origin != first; edge = round.edges [ edge ].next ) {

			out.corners.push ( first );
			out.corners.push ( round.edges [ edge ].origin );
			out.corners.push ( round.edges [ round.edges [ edge ].next ].origin );

		}

	}

}

bool play::forming_tear_cloth ( const physics::soft_rips& rips, forming_cloth& cloth ) {

	stock::spin_hold held ( forming_now.guard );
	stock::shared < physics::soft_form > whole = cloth.form;
	physics::soft_form form;
	int32_t points = whole.get ( )->rest.count ( ) + rips.splits.count ( );

	for ( int32_t from : rips.splits )
		if ( from < 0 || from >= whole.get ( )->rest.count ( ) )
			return false;

	for ( const physics::soft_tear& tear : rips.tears )
		if ( tear.corner < 0 || tear.corner >= whole.get ( )->faces.count ( ) * 3 || tear.point < 0 || tear.point >= points )
			return false;

	cloth.torn = stock::hash_bytes ( rips.splits.data ( ), static_cast < int64_t > ( rips.splits.count ( ) ) * 4 );
	cloth.torn = stock::hash_bytes ( rips.tears.data ( ), static_cast < int64_t > ( rips.tears.count ( ) ) * sizeof ( physics::soft_tear ), cloth.torn );

	if ( forming_known_cloth ( cloth ) )
		return true;

	physics::weaving_torn ( *whole.get ( ), rips, cloth.want.how, cloth.model == 0, form );
	cloth.form = stock::shared < physics::soft_form > ( stock::move ( form ), stock::memory_tag::ASSETS );
	forming_keep_cloth ( cloth );

	return true;

}

bool play::forming_known_cloth ( forming_cloth& out ) {

	for ( const forming_cloth& one : forming_now.open->cloths ) {

		if ( one.model != out.model || one.torn != out.torn || one.want != out.want )
			continue;

		out = one;

		return true;

	}

	return false;

}

void play::forming_keep_cloth ( const forming_cloth& made ) {

	stock::list < forming_cloth >& cloths = forming_now.open->cloths;

	if ( cloths.count ( ) == FORMING_FORMS_MOST ) {

		int32_t kept = 0;

		for ( forming_cloth& one : cloths )
			if ( one.form.holders ( ) > 1 )
				cloths [ kept++ ] = one;

		cloths.cut ( kept );

	}

	cloths.push ( made );

}

void play::forming_fill_body ( const forming_model* from, forming_cloth& made ) {

	physics::soft_form form;
	physics::fill_surface surface;
	stock::list < physics::tailor_step > steps;
	const forming_weave& want = made.want;

	if ( want.kind == soft_kind::BALL )
		physics::filling_ball ( want.size * want.scale, want.inside.cells, surface );

	if ( want.kind == soft_kind::BOX )
		physics::filling_box ( want.size * want.scale, want.inside.cells, surface );

	if ( from ) {

		for ( stock::vector3 point : from->points )
			surface.points.push ( point * want.scale );

		surface.pictures = from->pictures;
		surface.corners = from->corners;

	}

	forming_steps ( want, from != nullptr, steps, made.problem );

	if ( physics::filling_body ( surface, want.inside, form, made.problem ) ) {

		if ( !steps.empty ( ) ) {

			physics::tailoring_apply ( steps, form );
			physics::filling_weigh ( want.inside.mass, form );
			physics::squeezing_pack ( form, want.inside.stiffness, want.inside.bulge );

		}

		made.shape = forming_cloth_shape ( want, form );

	}

	made.form = stock::shared < physics::soft_form > ( stock::move ( form ), stock::memory_tag::ASSETS );

}

void play::forming_grow_hair ( const forming_model* from, forming_cloth& made ) {

	physics::soft_form form;
	physics::fill_surface scalp;
	const forming_weave& want = made.want;

	if ( from ) {

		for ( stock::vector3 point : from->points )
			scalp.points.push ( point * want.scale );

		scalp.corners = from->corners;

	} else {

		physics::filling_ball ( want.size * want.scale, FORMING_SCALP, scalp );

	}

	if ( physics::growing_hair ( scalp, want.hair, form, made.problem ) && !from )
		form.hair.ball = want.size * want.scale * 0.5f;

	made.shape = stock::hash_bytes ( form.rest.data ( ), static_cast < int64_t > ( form.rest.count ( ) ) * sizeof ( stock::vector3 ) );
	made.form = stock::shared < physics::soft_form > ( stock::move ( form ), stock::memory_tag::ASSETS );

}

bool play::forming_steps ( const forming_weave& want, bool model, stock::list < physics::tailor_step >& out, stock::text& why ) {

	if ( physics::tailoring_read ( want.steps.get ( ), out, why ) && physics::tailoring_suits ( out, want.kind == soft_kind::CLOTH, model, why ) )
		return true;

	out.clear ( );

	return false;

}

uint64_t play::forming_cloth_shape ( const forming_weave& want, const physics::soft_form& form ) {

	uint64_t shape = stock::hash_bytes ( form.rest.data ( ), static_cast < int64_t > ( form.rest.count ( ) ) * sizeof ( stock::vector3 ) );

	return want.steps.empty ( ) ? shape : stock::hash_bytes ( want.steps.get ( ), want.steps.size ( ), shape );

}

void play::forming_weave_cloth ( const forming_model* from, forming_cloth& made ) {

	stock::list < stock::vector3 > points;
	stock::list < physics::tailor_step > steps;
	physics::soft_form form;
	const forming_weave& want = made.want;

	forming_steps ( want, from != nullptr, steps, made.problem );

	if ( from ) {

		stock::list < stock::vector2 > pictures = from->pictures;
		stock::list < int32_t > corners = from->corners;

		for ( stock::vector3 point : from->points )
			points.push ( point * want.scale );

		for ( int32_t i = physics::tailoring_finer ( steps ); i > 0 && corners.count ( ) < FORMING_FINEST; i-- )
			physics::tailoring_split ( points, pictures, corners );

		physics::weaving_model ( points.data ( ), pictures.data ( ), points.count ( ), corners.data ( ), corners.count ( ) / 3, want.how, form, made.problem );

	} else {

		physics::weaving_sheet ( { want.size.x * want.scale.x, want.size.y * want.scale.y }, want.columns, want.rows, want.how, form );

	}

	if ( !steps.empty ( ) && !form.faces.empty ( ) ) {

		physics::tailoring_apply ( steps, form );
		physics::weaving_finish ( want.how, !from, form );

		if ( form.faces.empty ( ) )
			made.problem = stock::text ( "the steps cut all of the cloth away" );

	}

	made.shape = forming_cloth_shape ( want, form );
	made.form = stock::shared < physics::soft_form > ( stock::move ( form ), stock::memory_tag::ASSETS );

}

void play::forming_forget ( const char* path ) {

	stock::text full = animation::shelf_path ( path );
	stock::spin_hold held ( forming_now.guard );

	for ( int32_t i = 0; forming_now.open && i < forming_now.open->reliefs.count ( ); i++ ) {

		if ( forming_now.open->reliefs [ i ].get ( )->full != full )
			continue;

		forming_now.open->reliefs.remove ( i );
		forming_now.version.add ( 1 );

		return;

	}

	for ( int32_t i = 0; forming_now.open && i < forming_now.open->models.count ( ); i++ ) {

		if ( forming_now.open->models [ i ].full != full )
			continue;

		forming_now.open->models.remove ( i );
		forming_now.version.add ( 1 );

		return;

	}

}

void play::forming_close ( ) {

	models::surveys_close ( );

	stock::spin_hold held ( forming_now.guard );

	if ( forming_now.open )
		stock::destroy ( forming_now.open );

	forming_now.open = nullptr;

}

const play::forming_model& play::forming_model_of ( const char* path ) {

	stock::text full = animation::shelf_path ( path );

	if ( !forming_now.open )
		forming_now.open = stock::create < forming_shelf > ( stock::memory_tag::ASSETS );

	for ( const forming_model& one : forming_now.open->models )
		if ( one.full == full )
			return one;

	forming_model& made = forming_now.open->models.emplace ( );

	made.full = full;
	forming_read ( made );

	return made;

}

void play::forming_read ( forming_model& made ) {

	models::model data;

	made.failed = !models::model_load ( made.full, data, made.problem );

	if ( made.failed )
		return;

	made.points.reserve ( data.vertices.count ( ) );
	made.corners.reserve ( data.indices.count ( ) );

	for ( const models::model_vertex& one : data.vertices )
		made.points.push ( { one.position [ 0 ], one.position [ 1 ], one.position [ 2 ] } );

	for ( const models::model_vertex& one : data.vertices )
		made.pictures.push ( { one.uv [ 0 ], one.uv [ 1 ] } );

	for ( uint32_t one : data.indices )
		made.corners.push ( static_cast < int32_t > ( one ) );

	made.looks.resize ( data.indices.count ( ) / 3 );

	for ( int32_t i = 0; i < data.parts.count ( ); i++ )
		for ( int32_t c = 0; c < data.parts [ i ].index_count; c += 3 )
			made.looks [ ( data.parts [ i ].first_index + c ) / 3 ] = i;

	made.hash = stock::hash_bytes ( made.points.data ( ), static_cast < int64_t > ( made.points.count ( ) ) * sizeof ( stock::vector3 ) );
	made.hash = stock::hash_bytes ( made.corners.data ( ), static_cast < int64_t > ( made.corners.count ( ) ) * 4, made.hash );

}

void play::forming_make ( const forming_model& from, forming_form& made ) {

	stock::list < stock::vector3 > points;
	physics::mesh ground;
	physics::hull solid;

	points.reserve ( from.points.count ( ) );

	for ( stock::vector3 point : from.points )
		points.push ( point * made.scale );

	if ( made.want.kind == forming_kind::WRAP ) {

		if ( physics::hulls_wrap ( points.data ( ), points.count ( ), solid, made.problem ) )
			made.solids.push ( stock::move ( solid ) );

		return;

	}
	stock::list < int32_t > corners = from.corners;

	if ( made.scale.x * made.scale.y * made.scale.z < 0.0f )
		for ( int32_t i = 0; i + 2 < corners.count ( ); i += 3 )
			stock::swap ( corners [ i + 1 ], corners [ i + 2 ] );

	if ( physics::meshes_build ( points.data ( ), points.count ( ), corners.data ( ), corners.count ( ) / 3, ground, made.problem ) )
		made.ground = stock::shared < physics::mesh > ( stock::move ( ground ), stock::memory_tag::ASSETS );

}

void play::forming_split ( const forming_model& from, forming_form& made ) {

	const stock::vector3 whole = { 1.0f, 1.0f, 1.0f };

	if ( made.scale == whole ) {

		physics::splits_build ( from.points.data ( ), from.points.count ( ), from.corners.data ( ), from.corners.count ( ) / 3, made.want.split, made.solids, made.problem );

		return;

	}

	forming_form plain;

	forming_take ( from, whole, made.want, plain );
	made.problem = plain.problem;

	for ( const physics::hull& piece : plain.solids ) {

		stock::list < stock::vector3 > points;
		physics::hull solid;

		for ( stock::vector3 point : piece.points )
			points.push ( point * made.scale );

		if ( !physics::hulls_build ( points.data ( ), points.count ( ), solid, made.problem ) )
			return;

		made.solids.push ( stock::move ( solid ) );

	}

}