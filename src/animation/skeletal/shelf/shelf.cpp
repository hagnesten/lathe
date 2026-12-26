#include "animation/skeletal/shelf/shelf.h"
#include "animation/skeletal/ragdolls/ragdolls.h"
#include "animation/skeletal/retargeting/retargeting.h"
#include "animation/skeletal/roving/roving.h"
#include "animation/skeletal/stances/stances.h"
#include "animation/skeletal/variants/variants.h"
#include "animation/skeletal/wiring/wiring.h"
#include "models/lands/shaping/shaping.h"
#include "models/loading/loading.h"
#include "models/outfits/joining/joining.h"
#include "models/picking/picking.h"
#include "models/trees/covering/covering.h"
#include "content/holding/holding.h"
#include "content/packs/mounting/mounting.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit animation::shelf_hold animation::shelf_now;

void animation::shelf_open ( const stock::text& root ) {

	stock::spin_hold held ( shelf_now.guard );

	shelf_drop ( );
	shelf_root_keep ( root );
	shelf_get ( );

}

void animation::shelf_close ( ) {

	stock::spin_hold held ( shelf_now.guard );

	shelf_drop ( );

}

bool animation::shelf_root_keep ( const stock::text& root ) {

	if ( root.size ( ) >= SHELF_ROOT_MOST )
		return false;

	bool same = root.size ( ) == shelf_now.root_size;

	for ( int32_t i = 0; same && i < root.size ( ); i++ )
		same = shelf_now.root [ i ] == root.get ( ) [ i ];

	for ( int32_t i = 0; !same && i < root.size ( ); i++ )
		shelf_now.root [ i ] = root.get ( ) [ i ];

	shelf_now.root [ root.size ( ) ] = 0;
	shelf_now.root_size = root.size ( );

	return !same;

}

void animation::shelf_root ( const stock::text& root ) {

	stock::spin_hold held ( shelf_now.guard );

	if ( shelf_root_keep ( root ) )
		shelf_drop ( );

}

void animation::shelf_drop ( ) {

	if ( !shelf_now.open )
		return;

	auto every = [ ] ( const auto& ) { return true; };

	shelf_remove ( shelf_now.open->ragdolls, every );
	shelf_remove ( shelf_now.open->wirings, every );
	shelf_remove ( shelf_now.open->rovings, every );
	shelf_remove ( shelf_now.open->stances, every );
	shelf_remove ( shelf_now.open->models, every );
	shelf_remove ( shelf_now.open->machines, every );
	stock::destruct ( shelf_now.open );
	stock::release ( shelf_now.open );
	shelf_now.open = nullptr;

}

animation::shelf& animation::shelf_get ( ) {

	if ( !shelf_now.open ) {

		shelf_now.open = stock::construct < shelf > ( stock::allocate ( sizeof ( shelf ), stock::memory_tag::ASSETS ) );
		shelf_now.open->root = stock::text ( shelf_now.root, shelf_now.root_size );

	}

	return *shelf_now.open;

}

stock::text animation::shelf_full ( const char* path ) {

	stock::text given = stock::text ( path ? path : "" );
	const stock::text& root = shelf_get ( ).root;

	return stock::path_normalize ( stock::path_join ( root, given ) );

}

stock::text animation::shelf_beside ( const stock::text& path, const char* ending ) {

	stock::text bare = models::outfits_bare ( path );

	return stock::path_join ( stock::path_parent ( bare ), stock::writer ( ).add ( stock::path_stem ( bare ) ).add ( ending ).take ( ) );

}

bool animation::shelf_body ( const stock::text& full, const skeleton& bones, anatomy& out, uint64_t& stamp, stock::text& why ) {

	stock::list < uint8_t > bytes;

	anatomy_make ( bones, out );

	if ( !content::mounting_exists ( shelf_beside ( full, ".body" ) ) )
		return true;

	if ( !content::mounting_fetch ( shelf_beside ( full, ".body" ), "a body file", ANATOMY_FILE_MOST, bytes, why ) )
		return false;

	const char* letters = reinterpret_cast < const char* > ( bytes.data ( ) );

	stamp = machines_stamp ( letters, bytes.count ( ) );

	if ( anatomy_read ( letters, bytes.count ( ), bones, out, why ) )
		return true;

	anatomy_make ( bones, out );

	return false;

}

bool animation::shelf_motions ( const stock::text& full, motion_set& out, uint64_t& stamp, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( content::mounting_load ( shelf_beside ( full, ".motions" ), bytes ) != os::file_error::NONE )
		return true;

	const char* letters = reinterpret_cast < const char* > ( bytes.data ( ) );

	stamp = machines_stamp ( letters, bytes.count ( ) );

	if ( motions_read ( letters, bytes.count ( ), out, why ) )
		return true;

	out.clips.clear ( );

	return false;

}

bool animation::shelf_flesh ( const models::model& from, shelf_model& made ) {

	stock::list < uint8_t > bytes;

	made.flesh_full = models::flesh_path ( made.full );

	if ( content::mounting_load ( made.flesh_full, bytes ) != os::file_error::NONE )
		return true;

	made.flesh_stamp = machines_stamp ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	if ( !models::flesh_load ( bytes.data ( ), bytes.count ( ), from, made.flesh, made.flesh_problem ) ) {

		made.flesh = models::flesh ( );

		return false;

	}

	for ( models::flesh_region& region : made.flesh.regions ) {

		for ( models::flesh_shape& shape : region.shapes ) {

			shape.moves = stock::list < int16_t > ( );
			shape.turns = stock::list < int16_t > ( );

		}

	}

	return true;

}

bool animation::shelf_face_fit ( const anatomy& body, const skeleton& from, int32_t head, const stock::list < models::model_clip >& clips, const skeleton& to, face_plan& out, shelf_face& face, stock::text& why ) {

	int32_t own = faces_find ( body.faces, face.map.path.get ( ) );

	faces_reaches ( from, head, clips, face.from );
	face.own = own >= 0;

	if ( face.own )
		face.map = body.faces [ own ];
	else
		faces_fill ( face.from, to, body.parts [ ANATOMY_HEAD ], face.map );

	return faces_plan ( face.map, from, to, out, why );

}

bool animation::shelf_borrow ( const shelf_model& into, const anatomy& body, const stock::text& path, stock::list < models::model_clip >& out, shelf_face& face, stock::text& why ) {

	const skeleton& bones = into.bones;
	models::model from;
	skeleton from_bones;
	anatomy from_body;
	motion_set from_motions;
	retarget_plan plan;
	face_plan worn;
	stock::text full = shelf_full ( path.get ( ) );
	stock::text problem;
	uint64_t stamp = 0;
	bool fine = models::model_load ( full, from, problem ) && skeletons_make ( from, from_bones, problem ) && shelf_body ( full, from_bones, from_body, stamp, problem ) && shelf_motions ( full, from_motions, stamp, problem );

	if ( fine ) {

		motions_apply ( from_motions, from_bones, from.clips );
		face.map.path = path;
		fine = shelf_face_fit ( body, from_bones, from_body.parts [ ANATOMY_HEAD ], from.clips, bones, worn, face, problem );

		bool faces_only = ( from_body.parts [ ANATOMY_HIPS ] < 0 || body.parts [ ANATOMY_HIPS ] < 0 ) && !face.from.empty ( );

		fine = fine && ( faces_only || retargeting_plan ( from_bones, from_body, bones, body, plan, problem ) );
		plan.from.bones = &from_bones;
		plan.to.bones = &bones;
		plan.face = stock::move ( worn );

		if ( fine && !faces_only ) {

			int32_t fit = fits_find ( body.fits, path.get ( ) );

			retargeting_fit ( fit >= 0 ? body.fits [ fit ] : body_fit ( ), plan );
			touching_shape ( from, from_bones, from_body, plan.facing, plan.from_shape );
			plan.to_shape = into.shape;

		}

	}

	for ( int32_t c = 0; fine && c < from.clips.count ( ); c++ ) {

		models::model_clip fitted;

		fine = retargeting_clip ( plan, from.clips [ c ], fitted, problem );
		out.push ( stock::move ( fitted ) );

	}

	if ( !fine )
		why = stock::writer ( ).add ( "cannot borrow clips from " ).add ( path ).add ( ": " ).add ( problem ).take ( );

	return fine;

}

void animation::shelf_clips_borrow ( shelf_model& made ) {

	for ( const stock::text& path : made.body.borrowed ) {

		stock::list < models::model_clip > fitted;
		shelf_face face;

		if ( !shelf_borrow ( made, made.body, path, fitted, face, made.body_problem ) )
			continue;

		made.faces.push ( stock::move ( face ) );

		for ( models::model_clip& clip : fitted )
			if ( shelf_clip_find ( made, clip.name.get ( ) ) < 0 )
				made.clips.push ( stock::move ( clip ) );

	}

}

const animation::shelf_face* animation::shelf_face_find ( const shelf_model& in, const char* path ) {

	for ( const shelf_face& one : in.faces )
		if ( path && one.map.path == path )
			return &one;

	return nullptr;

}

stock::text animation::shelf_path ( const char* path ) {

	stock::spin_hold held ( shelf_now.guard );

	return shelf_full ( path );

}

const animation::shelf_model* animation::shelf_model_find ( const char* path ) {

	if ( !path || !path [ 0 ] )
		return nullptr;

	stock::spin_hold held ( shelf_now.guard );
	shelf& kept = shelf_get ( );

	for ( const shelf_model* one : kept.models )
		if ( one->path == path )
			return one;

	if ( kept.models.count ( ) >= SHELF_MODELS_MOST )
		return nullptr;

	shelf_model* made = stock::construct < shelf_model > ( stock::allocate ( sizeof ( shelf_model ), stock::memory_tag::ASSETS ) );

	made->path = stock::text ( path );
	made->full = shelf_full ( path );
	made->failed = !shelf_model_load ( *made );
	kept.models.push ( made );

	return made;

}

bool animation::shelf_model_load ( shelf_model& made ) {

	models::model data;
	stock::list < stock::transform > places;

	void* held = nullptr;

	if ( models::outfits_is ( made.full ) && models::outfits_file ( models::outfits_bare ( made.full ), made.outfit, made.outfit_problem ) )
		models::outfits_worn ( made.outfit, models::outfits_words ( made.full ), made.worn, made.outfit_problem );

	content::holding_take ( made.full, held, true );

	if ( held ) {

		data = stock::move ( *static_cast < models::model* > ( held ) );
		stock::destroy ( static_cast < models::model* > ( held ) );

	} else if ( !models::model_load ( made.full, data, made.problem ) ) {

		return false;

	}

	if ( !skeletons_make ( data, made.bones, made.problem ) )
		return false;

	const packing_limits& limits = shelf_get ( ).limits;

	made.clips = data.clips;
	made.skins = data.skins;
	made.body_full = shelf_beside ( made.full, ".body" );
	made.motions_full = shelf_beside ( made.full, ".motions" );
	shelf_body ( made.full, made.bones, made.body, made.body_stamp, made.body_problem );
	shelf_motions ( made.full, made.motions, made.motions_stamp, made.motions_problem );
	shelf_flesh ( data, made );
	touching_shape ( data, made.bones, made.body, stock::quaternion ( ), made.shape );
	shelf_clips_borrow ( made );
	made.clips_own = made.clips.count ( );

	for ( const models::model_clip& clip : made.clips )
		made.clip_lengths.push ( clip.length );

	motions_apply ( made.motions, made.bones, made.clips );
	skeletons_rest ( made.bones, made.rest );
	skeletons_places ( made.bones, made.rest, places );
	mirroring_plan ( made.bones, places, made.body.partners, made.mirrors );

	for ( const models::model_clip& clip : made.clips ) {

		packed_clip packed;
		pose held = made.rest;

		packing_pack ( clip, limits, packed );
		packing_hold ( made.bones, packed, held );
		made.packed.push ( stock::move ( packed ) );
		made.held.push ( stock::move ( held ) );

	}

	for ( const models::model_node& node : data.nodes )
		made.rest_worlds.push ( node.rest_world );

	shelf_sizes ( data, made );
	made.motion_root = shelf_motion_root ( made );

	return true;

}

int32_t animation::shelf_motion_root ( const shelf_model& made ) {

	int32_t joint = made.bones.root;

	for ( int32_t step = 0; joint >= 0 && step < SKELETONS_DEPTH_MOST && !shelf_moves ( made, joint ); step++ ) {

		int32_t only = -1;
		int32_t children = 0;

		for ( int32_t skinned : made.bones.skinned ) {

			if ( made.bones.joints [ skinned ].parent == joint ) {

				only = skinned;
				children++;

			}

		}

		if ( children != 1 )
			return joint;

		joint = only;

	}

	return joint;

}

bool animation::shelf_moves ( const shelf_model& made, int32_t joint ) {

	for ( const models::model_clip& clip : made.clips )
		for ( const models::model_channel& channel : clip.channels )
			if ( channel.node == joint && channel.path == MODEL_MOVE )
				return true;

	return false;

}

void animation::shelf_sizes ( const models::model& from, shelf_model& made ) {

	made.sizes.clear ( );

	for ( int32_t joint : made.bones.skinned ) {

		shelf_bone one;

		one.joint = joint;

		for ( int32_t i = 0; one.child < 0 && i < made.bones.joints.count ( ); i++ )
			if ( made.bones.joints [ i ].parent == joint )
				one.child = i;

		made.sizes.push ( one );

	}

	for ( int32_t v = 0; v < from.binds.count ( ); v++ ) {

		const models::model_bind& bind = from.binds [ v ];

		if ( bind.skin < 0 || bind.skin >= from.skins.count ( ) )
			continue;

		const models::model_skin& skin = from.skins [ bind.skin ];

		for ( int32_t k = 0; k < MODEL_INFLUENCES; k++ ) {

			if ( bind.weights [ k ] < SHELF_LEAN || bind.joints [ k ] < 0 || bind.joints [ k ] >= skin.joints.count ( ) )
				continue;

			int32_t joint = skin.joints [ bind.joints [ k ] ];
			stock::matrix4 inverse = bind.joints [ k ] < skin.inverse_binds.count ( ) ? skin.inverse_binds [ bind.joints [ k ] ] : stock::matrix4 ( );
			stock::vector3 local = stock::transform_point ( inverse, { bind.position [ 0 ], bind.position [ 1 ], bind.position [ 2 ] } );

			for ( shelf_bone& one : made.sizes ) {

				if ( one.joint != joint )
					continue;

				one.low = one.points == 0 ? local : stock::min ( one.low, local );
				one.high = one.points == 0 ? local : stock::max ( one.high, local );
				one.points++;

			}

		}

	}

}

const animation::shelf_machine* animation::shelf_machine_find ( const char* path ) {

	if ( !path || !path [ 0 ] )
		return nullptr;

	stock::spin_hold held ( shelf_now.guard );
	shelf& kept = shelf_get ( );

	for ( const shelf_machine* one : kept.machines )
		if ( one->path == path )
			return one;

	if ( kept.machines.count ( ) >= SHELF_MACHINES_MOST )
		return nullptr;

	shelf_machine* made = stock::construct < shelf_machine > ( stock::allocate ( sizeof ( shelf_machine ), stock::memory_tag::ASSETS ) );

	made->path = stock::text ( path );
	made->full = shelf_full ( path );
	made->failed = !shelf_machine_read ( path, 0, made->made, made->sources, made->problem );
	kept.machines.push ( made );

	return made;

}

bool animation::shelf_machine_read ( const char* path, int32_t depth, machine& out, stock::list < shelf_source >& sources, stock::text& why ) {

	stock::list < uint8_t > bytes;
	shelf_source source;

	source.full = shelf_full ( path );

	bool found = content::mounting_fetch ( source.full, "a state machine", MACHINES_FILE_MOST, bytes, why );

	source.stamp = found ? machines_stamp ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ) : 0;
	sources.push ( source );

	if ( !found )
		return false;

	if ( !machines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), out, why ) ) {

		if ( depth > 0 )
			why = stock::writer ( ).add ( path ).add ( ": " ).add ( why ).take ( );

		return false;

	}

	bool shares = !out.from.empty ( );

	for ( const machine_layer& layer : out.layers )
		shares = shares || !layer.from.empty ( );

	if ( shares && ( depth >= VARIANTS_DEEP || sources.count ( ) >= VARIANTS_FILES ) ) {

		why = stock::writer ( ).add ( "machines are made from one another too deep, or in a circle, at " ).add ( path ).take ( );

		return false;

	}

	if ( !out.from.empty ( ) ) {

		machine base;

		if ( !shelf_machine_read ( out.from.get ( ), depth + 1, base, sources, why ) )
			return false;

		variants_swap ( out, base );

		return true;

	}

	for ( int32_t l = 0; l < out.layers.count ( ); l++ ) {

		machine linked;

		if ( out.layers [ l ].from.empty ( ) )
			continue;

		if ( !shelf_machine_read ( out.layers [ l ].from.get ( ), depth + 1, linked, sources, why ) || !variants_link ( out, l, linked, why ) )
			return false;

	}

	return true;

}

bool animation::shelf_machine_save ( const char* path, const machine& made, stock::text& why ) {

	stock::text written;
	stock::text full = shelf_full ( path );

	machines_write ( made, written );

	if ( os::file_replace ( full, reinterpret_cast < const uint8_t* > ( written.get ( ) ), written.size ( ) ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( full ).get ( ) );

		return false;

	}

	shelf_forget ( path );

	return true;

}

const animation::shelf_ragdoll* animation::shelf_ragdoll_find ( const shelf_model& model, const char* path ) {

	stock::spin_hold held ( shelf_now.guard );
	shelf& kept = shelf_get ( );

	for ( const shelf_ragdoll* one : kept.ragdolls )
		if ( one->model == &model && one->path == path )
			return one;

	if ( kept.ragdolls.count ( ) >= SHELF_RAGDOLLS_MOST )
		return nullptr;

	shelf_ragdoll* made = stock::construct < shelf_ragdoll > ( stock::allocate ( sizeof ( shelf_ragdoll ), stock::memory_tag::ASSETS ) );
	stock::list < uint8_t > bytes;

	made->path = stock::text ( path );
	made->full = shelf_full ( path );
	made->model = &model;

	if ( !content::mounting_fetch ( made->full, "a ragdoll file", RAGDOLLS_FILE_MOST, bytes, made->problem ) ) {

		made->failed = true;

	} else {

		const char* letters = reinterpret_cast < const char* > ( bytes.data ( ) );

		made->stamp = machines_stamp ( letters, bytes.count ( ) );
		made->failed = !ragdolls_read ( letters, bytes.count ( ), model, made->plan, made->problem );

	}

	kept.ragdolls.push ( made );

	return made;

}

void animation::shelf_forget ( const char* path ) {

	stock::spin_hold held ( shelf_now.guard );

	if ( !shelf_now.open )
		return;

	shelf& kept = shelf_get ( );
	stock::text full = shelf_full ( path );
	auto named = [ & ] ( const auto& one ) { return one.full == full || one.path == path; };

	auto rests_on = [ & ] ( const shelf_model& one ) {

		bool found = named ( one ) || models::outfits_rests_on ( one.full, full ) || models::picking_rests_on ( one.full, full ) || models::trees_rests_on ( one.full, full ) || models::lands_rests_on ( one.full, full ) || one.body_full == full || one.motions_full == full || one.flesh_full == full;

		for ( const stock::text& borrowed : one.body.borrowed )
			found = found || shelf_full ( borrowed.get ( ) ) == full || shelf_beside ( shelf_full ( borrowed.get ( ) ), ".body" ) == full || shelf_beside ( shelf_full ( borrowed.get ( ) ), ".motions" ) == full;

		return found;

	};

	shelf_remove ( kept.ragdolls, [ & ] ( const shelf_ragdoll& one ) { return named ( one ) || rests_on ( *one.model ); } );
	shelf_remove ( kept.wirings, [ & ] ( const shelf_wiring& one ) { return named ( one ) || ( one.model && rests_on ( *one.model ) ); } );
	shelf_remove ( kept.rovings, [ & ] ( const shelf_roving& one ) { return named ( one ) || rests_on ( *one.model ); } );
	shelf_remove ( kept.stances, [ & ] ( const shelf_stances& one ) { return named ( one ) || ( one.model && rests_on ( *one.model ) ); } );
	shelf_remove ( kept.models, rests_on );
	shelf_remove ( kept.machines, [ & ] ( const shelf_machine& one ) {

		bool found = named ( one );

		for ( const shelf_source& source : one.sources )
			found = found || source.full == full;

		return found;

	} );

}

void animation::shelf_spare ( const stock::list < stock::text >& worn ) {

	stock::spin_hold held ( shelf_now.guard );

	if ( !shelf_now.open || shelf_now.open->models.count ( ) < SHELF_MODELS_FULL )
		return;

	shelf& kept = *shelf_now.open;
	auto idle = [ & ] ( const shelf_model& one ) { return models::outfits_is ( one.path ) && !worn.has ( one.path ); };

	shelf_remove ( kept.ragdolls, [ & ] ( const shelf_ragdoll& one ) { return idle ( *one.model ); } );
	shelf_remove ( kept.wirings, [ & ] ( const shelf_wiring& one ) { return one.model && idle ( *one.model ); } );
	shelf_remove ( kept.rovings, [ & ] ( const shelf_roving& one ) { return idle ( *one.model ); } );
	shelf_remove ( kept.stances, [ & ] ( const shelf_stances& one ) { return one.model && idle ( *one.model ); } );
	shelf_remove ( kept.models, idle );

}

bool animation::shelf_refresh ( const char* path ) {

	stock::list < uint8_t > bytes;
	stock::text full;
	uint64_t stamp = 0;

	{

		stock::spin_hold held ( shelf_now.guard );
		bool kept = false;

		if ( !shelf_now.open )
			return false;

		full = shelf_full ( path );

		for ( const shelf_machine* one : shelf_now.open->machines ) {

			for ( const shelf_source& source : one->sources ) {

				if ( source.full == full ) {

					stamp = source.stamp;
					kept = true;

				}

			}

		}

		for ( const shelf_model* one : shelf_now.open->models ) {

			if ( one->body_full == full ) {

				stamp = one->body_stamp;
				kept = true;

			}

			if ( one->motions_full == full ) {

				stamp = one->motions_stamp;
				kept = true;

			}

			if ( one->flesh_full == full ) {

				stamp = one->flesh_stamp;
				kept = true;

			}

			for ( const stock::text& borrowed : one->body.borrowed )
				kept = kept || shelf_beside ( shelf_full ( borrowed.get ( ) ), ".body" ) == full || shelf_beside ( shelf_full ( borrowed.get ( ) ), ".motions" ) == full;

		}

		for ( const shelf_ragdoll* one : shelf_now.open->ragdolls ) {

			if ( one->full == full ) {

				stamp = one->stamp;
				kept = true;

			}

		}

		for ( const shelf_wiring* one : shelf_now.open->wirings ) {

			if ( one->full == full ) {

				stamp = one->stamp;
				kept = true;

			}

		}

		for ( const shelf_roving* one : shelf_now.open->rovings ) {

			if ( one->full == full ) {

				stamp = one->stamp;
				kept = true;

			}

		}

		for ( const shelf_stances* one : shelf_now.open->stances ) {

			if ( one->full == full ) {

				stamp = one->stamp;
				kept = true;

			}

		}

		if ( !kept )
			return false;

	}

	stock::text why;

	if ( content::mounting_fetch ( full, "a file beside a model", SHELF_FILE_MOST, bytes, why ) && machines_stamp ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ) == stamp )
		return false;

	shelf_forget ( path );

	return true;

}

int32_t animation::shelf_clip_find ( const shelf_model& in, const char* name ) {

	for ( int32_t i = 0; name && i < in.clips.count ( ); i++ )
		if ( in.clips [ i ].name == name )
			return i;

	return -1;

}

int32_t animation::shelf_track_find ( const packed_clip& in, int32_t node, int32_t path ) {

	for ( int32_t i = 0; i < in.tracks.count ( ); i++ )
		if ( in.tracks [ i ].node == node && in.tracks [ i ].path == path && in.tracks [ i ].keys > 0 )
			return i;

	return -1;

}