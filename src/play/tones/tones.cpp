#include "play/tones/tones.h"
#include "content/packs/mounting/mounting.h"
#include "sound/tones/weave/weave.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"

sound::block_kind* play::tones_find ( hearing_state& state, const stock::text& path ) {

	for ( const tone_file& one : state.tones )
		if ( one.path == path )
			return one.kind;

	tone_file made;

	made.path = path;
	tones_load ( state, made );
	state.tones.push ( stock::move ( made ) );

	return state.tones.back ( ).kind;

}

bool play::tones_load ( hearing_state& state, tone_file& one ) {

	stock::text full = hearing_path ( state, one.path );
	os::file_facts facts;
	stock::list < uint8_t > bytes;
	stock::list < const sound::clip* > files;
	stock::text why = stock::text ( "the file cannot be read" );
	sound::tone read;
	sound::block_kind made;
	bool loose = os::file_look ( full, facts ) == os::file_error::NONE;

	one.stamp = loose ? facts.modified : -1;
	one.size = loose ? facts.size : -1;

	bool fine = content::mounting_load ( full, bytes ) == os::file_error::NONE && sound::tone_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), read, why );

	one.grains.clear ( );

	for ( const sound::tone_node& node : read.nodes ) {

		bool grains = node.kind == sound::tone_kind::GRAINS;

		files.push ( grains ? hearing_rig_clip ( &state, node.from ) : nullptr );

		if ( grains )
			one.grains.push ( node.from );

	}

	if ( !fine || !sound::weave_make ( read, files, state.mixer.settings.sample_rate, made, why ) ) {

		state.problem = stock::writer ( ).add ( "the tone " ).add ( one.path ).add ( ": " ).add ( why ).take ( );

		return false;

	}

	if ( !one.kind ) {

		one.kind = stock::create < sound::block_kind > ( stock::memory_tag::SOUND );
		one.kind->name = one.path;
		one.kind->filed = true;
		state.rack.kinds.push ( one.kind );

	}

	sound::block_adopt ( *one.kind, made );

	return true;

}

void play::tones_check ( hearing_state& state ) {

	for ( tone_file& each : state.tones ) {

		os::file_facts facts;
		bool found = os::file_look ( hearing_path ( state, each.path ), facts ) == os::file_error::NONE;

		if ( found && ( facts.modified != each.stamp || facts.size != each.size ) && tones_load ( state, each ) )
			hearing_again ( state, each.path );

	}

}