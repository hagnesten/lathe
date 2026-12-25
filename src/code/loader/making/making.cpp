#include "code/loader/making/making.h"
#include "image/picture/picture.h"
#include "image/pressed/pressed.h"
#include "models/gathering/gathering.h"
#include "models/stored/stored.h"
#include "sound/formats/pressed/pressed.h"
#include "sound/sources/clip/clip.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

const lathe::import_calls code::making_calls = { making_picture, making_mesh, making_sound, making_data, making_fail, making_number };

const char* code::making_kind_name ( lathe::import_kind kind ) {

	const char* names [ ] = { "picture", "model", "sound", "data" };

	return names [ static_cast < int32_t > ( kind ) ];

}

bool code::making_run ( void* run, const stock::text& name, const stock::list < uint8_t >& bytes, stock::list < uint8_t >& out, stock::text& why, lathe::import_kind kind ) {

	stock::list < uint8_t > held;
	making_state state;
	lathe::import_source from;
	lathe::import_result into;

	held.reserve ( bytes.count ( ) + 1 );
	held.add ( bytes.data ( ), bytes.count ( ) );
	held.push ( 0 );
	out.clear ( );

	state.kind = kind;
	state.out = &out;
	from.calls = &making_calls;
	from.name = name.get ( );
	from.bytes = held.data ( );
	from.size = bytes.count ( );
	into.calls = &making_calls;
	into.self = &state;

	reinterpret_cast < void ( * ) ( const lathe::import_source&, lathe::import_result& ) > ( run ) ( from, into );

	if ( !state.failed && !state.given )
		making_refuse ( state, stock::writer ( ).add ( "the importer gave no " ).add ( making_kind_name ( kind ) ).get ( ) );

	if ( !state.failed && kind == lathe::import_kind::MODEL && !models::gather_finish ( state.shape, state.why ) )
		state.failed = true;

	if ( !state.failed && kind == lathe::import_kind::MODEL && !models::stored_write ( state.shape, out ) )
		making_refuse ( state, "the model is too large" );

	if ( state.failed )
		out.clear ( );

	why = state.why;

	return !state.failed;

}

void code::making_refuse ( making_state& state, const char* words ) {

	if ( state.failed )
		return;

	state.failed = true;
	state.why = stock::text ( words );

}

bool code::making_takes ( making_state& state, lathe::import_kind kind ) {

	if ( state.failed )
		return false;

	if ( state.kind == kind && ( !state.given || kind == lathe::import_kind::MODEL || kind == lathe::import_kind::DATA ) )
		return true;

	stock::writer said;

	if ( state.kind == kind )
		said.add ( "the importer gave two " ).add ( making_kind_name ( kind ) ).letter ( 's' );
	else
		said.add ( "the importer is marked " ).add ( making_kind_name ( state.kind ) ).add ( " but gave a " ).add ( making_kind_name ( kind ) );

	making_refuse ( state, said.get ( ) );

	return false;

}

void code::making_picture ( void* self, int32_t width, int32_t height, const uint8_t* pixels, const float* light ) {

	making_state& state = *static_cast < making_state* > ( self );
	image::picture made;

	if ( !making_takes ( state, lathe::import_kind::PICTURE ) )
		return;

	if ( ( !pixels && !light ) || !image::size_allowed ( width, height ) || !made.create ( width, height, light ? image::layout::RGBA32F : image::layout::RGBA8 ) ) {

		making_refuse ( state, stock::writer ( ).add ( "a picture cannot be " ).number ( width ).add ( " by " ).number ( height ).get ( ) );

		return;

	}

	made.srgb = !light;
	stock::bytes_copy ( made.pixels, light ? reinterpret_cast < const uint8_t* > ( light ) : pixels, made.bytes ( ) );
	image::pressed_write ( made, *state.out );
	state.given = true;

}

bool code::making_mesh_fits ( making_state& state, const lathe::import_mesh& one ) {

	stock::text name ( one.name && *one.name ? one.name : "a mesh" );
	int32_t corners = one.corners ? one.corner_count : one.count;

	if ( !one.points || one.count < 3 || corners < 3 || corners % 3 != 0 ) {

		making_refuse ( state, stock::writer ( ).add ( name ).add ( " needs points and three corners for every triangle; it has " ).number ( one.count ).add ( " points and " ).number ( corners ).add ( " corners" ).get ( ) );

		return false;

	}

	if ( one.count > MODEL_VERTICES_MOST || state.shape.nodes.count ( ) >= MODEL_FIXTURES_MOST ) {

		making_refuse ( state, stock::writer ( ).add ( name ).add ( " is too much for one model" ).get ( ) );

		return false;

	}

	for ( int32_t i = 0; one.corners && i < corners; i++ ) {

		if ( one.corners [ i ] < static_cast < uint32_t > ( one.count ) )
			continue;

		making_refuse ( state, stock::writer ( ).add ( name ).add ( " uses point " ).natural ( one.corners [ i ] ).add ( " and has " ).number ( one.count ).get ( ) );

		return false;

	}

	for ( int32_t i = 0; i < one.count; i++ ) {

		if ( stock::is_finite ( one.points [ i ].x ) && stock::is_finite ( one.points [ i ].y ) && stock::is_finite ( one.points [ i ].z ) )
			continue;

		making_refuse ( state, stock::writer ( ).add ( name ).add ( " has a point that is not a number, point " ).number ( i ).get ( ) );

		return false;

	}

	return true;

}

void code::making_mesh ( void* self, const lathe::import_mesh* one ) {

	making_state& state = *static_cast < making_state* > ( self );
	models::gathering shape;
	models::model_node node;

	if ( !making_takes ( state, lathe::import_kind::MODEL ) || !one || !making_mesh_fits ( state, *one ) )
		return;

	int32_t corners = one->corners ? one->corner_count : one->count;
	int32_t first_part = state.shape.parts.count ( );

	models::gather_look ( shape, stock::text ( one->material && *one->material ? one->material : "Material" ) );
	shape.smooth = one->smooth;
	shape.positions.add ( &one->points [ 0 ].x, one->count * 3 );

	if ( one->normals )
		shape.normals.add ( &one->normals [ 0 ].x, one->count * 3 );

	for ( int32_t i = 0; one->uvs && i < one->count; i++ ) {

		shape.uvs.push ( one->uvs [ i ].x );
		shape.uvs.push ( 1.0f - one->uvs [ i ].y );

	}

	models::gathered_look& look = shape.looks [ 0 ];

	stock::bytes_copy ( look.color, &one->color.x, sizeof ( look.color ) );
	stock::bytes_copy ( look.glow, &one->glow.x, sizeof ( look.glow ) );
	look.metal = one->metal;
	look.rough = one->rough;

	for ( int32_t i = 0; i < corners; i += 3 ) {

		shape.face.clear ( );

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t point = one->corners ? static_cast < int32_t > ( one->corners [ i + k ] ) : i + k;

			shape.face.push ( models::gathered_corner { point, one->uvs ? point : -1, one->normals ? point : -1, -1 } );

		}

		models::gather_face ( shape );

	}

	node.name = stock::text ( one->name && *one->name ? one->name : "Mesh" );

	if ( !models::gather_build ( shape, stock::text ( ), state.shape.nodes.count ( ), -1, state.shape, state.why ) ) {

		state.failed = true;

		return;

	}

	for ( int32_t i = first_part; i < state.shape.parts.count ( ); i++ )
		state.shape.parts [ i ].image = making_image ( state, one->picture );

	state.shape.nodes.push ( stock::move ( node ) );
	state.given = true;

}

int32_t code::making_image ( making_state& state, const char* name ) {

	models::model_image made;

	if ( !name || !*name )
		return -1;

	made.name = models::gather_name ( stock::text ( name ) );

	for ( int32_t i = 0; i < state.shape.images.count ( ); i++ )
		if ( state.shape.images [ i ].name == made.name )
			return i;

	made.source = state.shape.images.count ( );
	state.shape.images.push ( stock::move ( made ) );

	return state.shape.images.count ( ) - 1;

}

void code::making_sound ( void* self, int32_t channels, int32_t rate, const float* samples, int64_t frames ) {

	making_state& state = *static_cast < making_state* > ( self );
	sound::clip made;

	if ( !making_takes ( state, lathe::import_kind::SOUND ) )
		return;

	if ( !samples || frames < 1 || channels < 1 || frames > MAKING_SAMPLES_MOST / channels || !made.make ( channels, rate, static_cast < int32_t > ( frames ) ) ) {

		making_refuse ( state, stock::writer ( ).add ( "a sound cannot have " ).number ( frames ).add ( " frames, " ).number ( channels ).add ( " channels and " ).number ( rate ).add ( " Hz" ).get ( ) );

		return;

	}

	for ( int64_t i = 0; i < frames * channels; i++ )
		made.samples [ i ] = stock::is_finite ( samples [ i ] ) ? samples [ i ] : 0.0f;

	sound::pressed_write ( made, *state.out );
	state.given = true;

}

void code::making_data ( void* self, const void* bytes, int64_t size ) {

	making_state& state = *static_cast < making_state* > ( self );

	if ( !making_takes ( state, lathe::import_kind::DATA ) )
		return;

	if ( size < 0 || ( size > 0 && !bytes ) || size > MAKING_DATA_MOST - state.out->count ( ) ) {

		making_refuse ( state, "the importer gave more than 1 GB of data" );

		return;

	}

	state.out->add ( static_cast < const uint8_t* > ( bytes ), static_cast < int32_t > ( size ) );
	state.given = true;

}

void code::making_fail ( void* self, const char* words, int32_t line ) {

	making_state& state = *static_cast < making_state* > ( self );
	stock::writer said;
	stock::text given ( words && *words ? words : "the importer could not read it" );

	if ( line > 0 )
		said.add ( "line " ).number ( line ).add ( ": " );

	said.add ( given.part ( 0, MAKING_WORDS_MOST ) );
	making_refuse ( state, said.get ( ) );

}

void code::making_check ( void* run, const stock::text& name, const stock::list < uint8_t >& bytes, stock::list < content::asked_note >& out ) {

	const lathe::check_calls calls = { making_say };
	stock::list < uint8_t > held;
	lathe::import_source from;
	lathe::check_notes notes;

	held.reserve ( bytes.count ( ) + 1 );
	held.add ( bytes.data ( ), bytes.count ( ) );
	held.push ( 0 );
	from.calls = &making_calls;
	from.name = name.get ( );
	from.bytes = held.data ( );
	from.size = bytes.count ( );
	notes.calls = &calls;
	notes.self = &out;

	reinterpret_cast < void ( * ) ( const lathe::import_source&, lathe::check_notes& ) > ( run ) ( from, notes );

}

void code::making_say ( void* self, const char* words, int32_t line ) {

	stock::list < content::asked_note >& out = *static_cast < stock::list < content::asked_note >* > ( self );

	if ( out.count ( ) >= MAKING_NOTES_MOST )
		return;

	stock::text given ( words && *words ? words : "something is wrong with it" );

	out.push ( content::asked_note { given.part ( 0, MAKING_WORDS_MOST ), stock::max ( line, 0 ) } );

}

int32_t code::making_number ( const char* letters, int32_t size, double* out ) {

	double read = 0.0;

	if ( !letters || size < 1 || !out )
		return 0;

	stock::scanned found = stock::scan_real ( letters, size, read );

	if ( !found.fine || !stock::is_finite ( read ) )
		return 0;

	*out = read;

	return found.used;

}