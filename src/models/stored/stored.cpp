#include "models/stored/stored.h"
#include "models/flaking/flaking.h"

bool models::stored_is ( const uint8_t* bytes, int64_t size ) {

	uint64_t mark = 0;

	if ( size < 8 )
		return false;

	stock::bytes_copy ( &mark, bytes, 8 );

	return mark == STORED_MARK || mark == STORED_MARK_BEFORE_FAR || mark == STORED_MARK_BEFORE_FLAKES || mark == STORED_MARK_BEFORE_TINTS || mark == STORED_MARK_BEFORE_FACES || mark == STORED_MARK_BEFORE_THIN;

}

bool models::stored_write ( const model& from, stock::list < uint8_t >& out ) {

	stored_tape tape;
	model copy = from;
	uint64_t mark = STORED_MARK;

	out.clear ( );
	tape.out = &out;
	stored_value ( tape, mark );
	stored_model ( tape, copy );

	return !tape.bad;

}

bool models::stored_read ( const uint8_t* bytes, int64_t size, model& out, stock::text& why ) {

	stored_tape tape;

	out = model ( );

	if ( stored_is ( bytes, size ) ) {

		tape.bytes = bytes;
		tape.size = size;
		tape.at = 8;
		tape.thin = bytes [ 7 ] != static_cast < uint8_t > ( STORED_MARK_BEFORE_THIN >> 56 );
		tape.faces = tape.thin && bytes [ 7 ] != static_cast < uint8_t > ( STORED_MARK_BEFORE_FACES >> 56 );
		tape.far = bytes [ 7 ] == static_cast < uint8_t > ( STORED_MARK >> 56 );
		tape.flakes = tape.far || bytes [ 7 ] == static_cast < uint8_t > ( STORED_MARK_BEFORE_FAR >> 56 );
		tape.tints = tape.flakes || bytes [ 7 ] == static_cast < uint8_t > ( STORED_MARK_BEFORE_FLAKES >> 56 );
		stored_model ( tape, out );

		if ( !tape.bad && tape.at == size && model_valid ( out, why ) && stored_sound ( out ) && flaking_sound ( out ) ) {

			model_bounds ( out );

			return true;

		}

	}

	out = model ( );
	why = stock::text ( "the stored model is damaged" );

	return false;

}

bool models::stored_sound ( const model& made ) {

	int32_t nodes = made.nodes.count ( );
	int32_t images = made.images.count ( );

	for ( const model_part& one : made.parts ) {

		const int32_t drawn [ 5 ] = { one.image, one.bumps, one.finish, one.glow_image, one.shade_image };

		if ( one.node < -1 || one.node >= nodes || one.skin < -1 || one.skin >= made.skins.count ( ) )
			return false;

		for ( int32_t image : drawn )
			if ( image < -1 || image >= images )
				return false;

	}

	for ( const model_node& one : made.nodes )
		if ( one.parent < -1 || one.parent >= nodes || one.weights.count ( ) > MODEL_MORPHS_MOST )
			return false;

	for ( const model_clip& clip : made.clips )
		for ( const model_channel& one : clip.channels )
			if ( one.node < 0 || one.node >= nodes || one.path < MODEL_MOVE || one.path > MODEL_WEIGHTS || one.blend < MODEL_STEP || one.blend > MODEL_CUBIC || one.parts < 0 || one.parts > MODEL_MORPHS_MOST || static_cast < int64_t > ( one.times.count ( ) ) * model_channel_parts ( one ) * ( one.blend == MODEL_CUBIC ? 3 : 1 ) > one.values.count ( ) )
				return false;

	for ( const model_skin& one : made.skins ) {

		if ( one.joints.count ( ) > MODEL_JOINTS_MOST || one.inverse_binds.count ( ) > one.joints.count ( ) )
			return false;

		for ( int32_t joint : one.joints )
			if ( joint < 0 || joint >= nodes )
				return false;

	}

	for ( const model_bind& one : made.binds )
		if ( one.skin < -1 || one.skin >= made.skins.count ( ) )
			return false;

	for ( const model_morph& one : made.morphs )
		if ( one.node < -1 || one.node >= nodes || one.target < 0 || one.target >= MODEL_MORPHS_MOST || one.first_vertex < 0 || one.count < 0 || one.count > made.vertices.count ( ) - one.first_vertex || ( !one.positions.empty ( ) && one.positions.count ( ) / 3 < one.count ) || ( !one.normals.empty ( ) && one.normals.count ( ) / 3 < one.count ) )
			return false;

	return made.binds.empty ( ) || made.binds.count ( ) == made.vertices.count ( );

}

void models::stored_bytes ( stored_tape& tape, void* data, int64_t size ) {

	if ( tape.out ) {

		tape.bad = tape.bad || size > STORED_BYTES_MOST - tape.out->count ( );

		if ( !tape.bad )
			tape.out->add ( static_cast < const uint8_t* > ( data ), static_cast < int32_t > ( size ) );

		return;

	}

	if ( tape.bad || size > tape.size - tape.at ) {

		tape.bad = true;

		return;

	}

	stock::bytes_copy ( data, tape.bytes + tape.at, size );
	tape.at += size;

}

int32_t models::stored_count ( stored_tape& tape, int32_t count, int64_t least ) {

	stored_value ( tape, count );

	if ( tape.out )
		return count;

	if ( tape.bad || count < 0 || count * least > tape.size - tape.at ) {

		tape.bad = true;

		return 0;

	}

	return count;

}

void models::stored_text ( stored_tape& tape, stock::text& value ) {

	stock::list < char > letters;

	letters.add ( value.get ( ), value.size ( ) < STORED_NAME_MOST ? value.size ( ) : STORED_NAME_MOST );
	stored_plain ( tape, letters );

	if ( !tape.out )
		value = stock::text ( letters.data ( ), letters.count ( ) );

}

void models::stored_flag ( stored_tape& tape, bool& value ) {

	uint8_t kept = value ? 1 : 0;

	stored_value ( tape, kept );
	value = kept == 1;

}

void models::stored_model ( stored_tape& tape, model& one ) {

	if ( tape.tints )
		stored_plain ( tape, one.vertices );
	else
		stored_bare_vertices ( tape, one.vertices );

	stored_plain ( tape, one.indices );
	stored_plain ( tape, one.binds );
	one.parts.resize ( stored_count ( tape, one.parts.count ( ), 88 ) );

	for ( model_part& part : one.parts )
		stored_part ( tape, part );

	one.images.resize ( stored_count ( tape, one.images.count ( ), 12 ) );

	for ( model_image& image : one.images ) {

		stored_value ( tape, image.source );
		stored_text ( tape, image.name );
		stored_plain ( tape, image.bytes );

	}

	one.nodes.resize ( stored_count ( tape, one.nodes.count ( ), 249 ) );

	for ( model_node& node : one.nodes )
		stored_node ( tape, node );

	one.clips.resize ( stored_count ( tape, one.clips.count ( ), 12 ) );

	for ( model_clip& clip : one.clips )
		stored_clip ( tape, clip );

	one.skins.resize ( stored_count ( tape, one.skins.count ( ), 12 ) );

	for ( model_skin& skin : one.skins ) {

		stored_text ( tape, skin.name );
		stored_plain ( tape, skin.joints );
		stored_plain ( tape, skin.inverse_binds );

	}

	one.morphs.resize ( stored_count ( tape, one.morphs.count ( ), 25 ) );

	for ( model_morph& morph : one.morphs ) {

		stored_value ( tape, morph.node );
		stored_value ( tape, morph.target );
		stored_value ( tape, morph.first_vertex );
		stored_value ( tape, morph.count );
		stored_flag ( tape, morph.bound );
		stored_plain ( tape, morph.positions );
		stored_plain ( tape, morph.normals );

	}

	if ( tape.flakes ) {

		stored_plain ( tape, one.flakes );
		stored_plain ( tape, one.flake_indices );

	}

	if ( tape.far )
		stored_value ( tape, one.far );

}

void models::stored_bare_vertices ( stored_tape& tape, stock::list < model_vertex >& values ) {

	static_assert ( sizeof ( model_vertex ) == STORED_BARE_VERTEX + sizeof ( model_vertex::tint ), "older files keep a point without its tint" );

	values.resize ( stored_count ( tape, values.count ( ), STORED_BARE_VERTEX ) );

	for ( model_vertex& one : values )
		stored_bytes ( tape, &one, STORED_BARE_VERTEX );

}

void models::stored_part ( stored_tape& tape, model_part& one ) {

	stored_value ( tape, one.first_index );
	stored_value ( tape, one.index_count );
	stored_value ( tape, one.color );
	stored_value ( tape, one.metal );
	stored_value ( tape, one.rough );
	stored_text ( tape, one.material );
	stored_value ( tape, one.image );
	stored_value ( tape, one.bumps );
	stored_value ( tape, one.finish );
	stored_value ( tape, one.bump_scale );
	stored_value ( tape, one.node );
	stored_value ( tape, one.skin );
	stored_value ( tape, one.glow );
	stored_value ( tape, one.glow_image );
	stored_value ( tape, one.shade_image );
	stored_value ( tape, one.shade_strength );
	stored_value ( tape, one.cutout );

	if ( tape.thin )
		stored_flag ( tape, one.thin );

	if ( tape.faces )
		stored_plain ( tape, one.faces );

	if ( tape.flakes ) {

		stored_value ( tape, one.first_flake );
		stored_value ( tape, one.flake_count );

	}

}

void models::stored_node ( stored_tape& tape, model_node& one ) {

	stored_value ( tape, one.parent );
	stored_text ( tape, one.name );
	stored_value ( tape, one.rest.position );
	stored_value ( tape, one.rest.rotation );
	stored_value ( tape, one.rest.scale );
	stored_flag ( tape, one.fixed );
	stored_value ( tape, one.matrix );
	stored_value ( tape, one.rest_world );
	stored_value ( tape, one.rest_inverse );
	stored_plain ( tape, one.weights );
	one.morph_names.resize ( stored_count ( tape, one.morph_names.count ( ), 4 ) );

	for ( stock::text& name : one.morph_names )
		stored_text ( tape, name );

}

void models::stored_clip ( stored_tape& tape, model_clip& one ) {

	stored_text ( tape, one.name );
	stored_value ( tape, one.length );
	one.channels.resize ( stored_count ( tape, one.channels.count ( ), 24 ) );

	for ( model_channel& channel : one.channels ) {

		stored_value ( tape, channel.node );
		stored_value ( tape, channel.path );
		stored_value ( tape, channel.blend );
		stored_value ( tape, channel.parts );
		stored_plain ( tape, channel.times );
		stored_plain ( tape, channel.values );

	}

}