#include "tests/carrying_tests/carrying_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/figures_tests/figures_tests.h"
#include "animation/skeletal/motions/motions.h"
#include "animation/skeletal/ragdolls/ragdolls.h"
#include "animation/skeletal/roving/roving.h"
#include "animation/skeletal/shelf/shelf.h"
#include "animation/skeletal/stances/stances.h"
#include "animation/skeletal/wiring/wiring.h"
#include "content/packs/mounting/mounting.h"
#include "content/packs/writing/writing.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::carrying_write ( const stock::text& root, const char* path, const char* words ) {

	os::file_replace ( stock::path_join ( root, path ), reinterpret_cast < const uint8_t* > ( words ), stock::length ( words ) );

}

bool tests::carrying_packed ( const ship::ship_result& in, const char* path ) {

	for ( const content::billet_source& one : in.packed )
		if ( one.path == path )
			return true;

	return false;

}

void tests::ship_takes_all_that_animates_a_character ( check& report ) {

	const char* wanted [ ] = { "hero.glb", "hero.body", "hero.flesh", "lender.glb", "lender.motions", "hero.machine", "base.machine", "hero.ragdoll", "hero.rig", "hero.rove", "hero.stances" };
	const char* scene = "lathe scene 1\n@1 entity\n@1 model_3d.path \"hero.glb\"\n@1 animator_3d.machine \"hero.machine\"\n@1 ragdoll_3d.description \"hero.ragdoll\"\n@1 rig_3d.rig \"hero.rig\"\n@1 rove_3d.rove \"hero.rove\"\n@1 stances_3d.stances \"hero.stances\"\n";
	figures_bench made;
	animation::motion_set motions;
	animation::motion_clip wave;
	animation::motion_track nod;
	animation::motion_key key;
	stock::text words;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	nod.joint = stock::text ( "Head" );
	nod.keys.push ( key );
	key.time = 1.0f;
	nod.keys.push ( key );
	wave.name = stock::text ( "Wave" );
	wave.tracks.push ( nod );
	motions.clips.push ( wave );
	animation::motions_write ( motions, words );
	os::file_copy ( stock::path_join ( made.root, "hero.glb" ), stock::path_join ( made.root, "lender.glb" ) );
	carrying_write ( made.root, "lender.motions", words.get ( ) );
	carrying_write ( made.root, "hero.body", "{ \"borrow\": [ \"lender.glb\" ] }" );
	carrying_write ( made.root, "hero.flesh", "flesh" );
	carrying_write ( made.root, "base.machine", "{ \"layers\": [ { \"name\": \"Base\", \"states\": [ { \"name\": \"Idle\", \"clip\": \"Idle\" } ] } ] }" );
	carrying_write ( made.root, "hero.machine", "{ \"from\": \"base.machine\", \"clips\": [ { \"clip\": \"Idle\", \"to\": \"Wave\" } ] }" );
	carrying_write ( made.root, "hero.rig", "{ \"nodes\": [ ] }" );
	carrying_write ( made.root, "hero.rove", "{ \"clips\": [ { \"clip\": \"Walk\" } ] }" );
	carrying_write ( made.root, "hero.stances", "{ \"stances\": [ { \"name\": \"Nod\" } ] }" );
	report.expect ( figures_act ( made, stock::writer ( ).add ( "ragdoll_create path=hero.ragdoll id=@" ).natural ( made.hero ).get ( ) ).fine, "a character gets every kind of file" );

	ship::ship_request asked;
	ship::ship_result result;
	content::billet_report wrote;
	stock::text why;
	stock::text pack = stock::path_join ( made.root, "game.billet" );
	stock::text away = stock::path_join ( made.root, "Shipped" );

	asked.content = made.root;
	report.expect ( ship::ship_files ( asked, stock::text ( scene ), result ), result.problem.get ( ) );

	for ( const char* one : wanted )
		report.expect ( carrying_packed ( result, one ), one );

	report.expect ( content::billet_write ( pack, result.packed, nullptr, wrote, why ) && content::mounting_add ( away, pack, why ), why.get ( ) );
	animation::shelf_close ( );
	animation::shelf_open ( away );

	const animation::shelf_model* model = animation::shelf_model_find ( "hero.glb" );
	const animation::shelf_machine* machine = animation::shelf_machine_find ( "hero.machine" );

	report.expect ( model && !model->failed && animation::shelf_clip_find ( *model, "Wave" ) >= 0, "a shipped character has the clips it borrows, with nothing beside its pack" );
	report.expect ( machine && !machine->failed, machine ? machine->problem.get ( ) : "the machine is there" );

	if ( model && !model->failed ) {

		const animation::shelf_ragdoll* ragdoll = animation::shelf_ragdoll_find ( *model, "hero.ragdoll" );
		const animation::shelf_wiring* rig = animation::shelf_wiring_find ( model, "hero.rig" );
		const animation::shelf_roving* rove = animation::shelf_roving_find ( model, "hero.rove" );

		report.expect ( ragdoll && !ragdoll->failed, ragdoll ? ragdoll->problem.get ( ) : "the ragdoll is there" );
		report.expect ( rig && !rig->failed, rig ? rig->problem.get ( ) : "the rig is there" );
		const animation::shelf_stances* stances = animation::shelf_stances_find ( model, "hero.stances" );

		report.expect ( rove && !rove->failed, rove ? rove->problem.get ( ) : "the rove file is there" );
		report.expect ( stances && !stances->failed, stances ? stances->problem.get ( ) : "the stances are there" );

	}

	content::mounting_drop ( away );
	figures_bench_close ( made );

}

void tests::carrying_tests ( suite& into ) {

	into.add ( "ship_takes_all_that_animates_a_character", ship_takes_all_that_animates_a_character );

}