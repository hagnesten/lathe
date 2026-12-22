#include "tests/wiring_tests/wiring_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/limbs_tests/limbs_tests.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"

constinit const char* const tests::wiring_test_file =
	"{ \"controls\": [ { \"name\": \"crouch\", \"value\": 0.5, \"least\": 0, \"most\": 2 } ], \"nodes\": [ "
	"{ \"name\": \"foot\", \"kind\": \"joint\", \"joint\": \"Foot\" }, "
	"{ \"name\": \"depth\", \"kind\": \"multiply\", \"a\": \"crouch\", \"b\": -0.2 }, "
	"{ \"name\": \"down\", \"kind\": \"combine\", \"y\": \"depth\" }, "
	"{ \"name\": \"hips\", \"kind\": \"move\", \"joint\": \"Hips\", \"by\": \"down\" }, "
	"{ \"name\": \"plant\", \"kind\": \"reach\", \"joint\": \"Foot\", \"at\": \"foot\", \"pole\": [ 0, 0, 1 ] } ] }";

bool tests::wiring_open ( check& report, const char* letters, animation::wiring& made ) {

	stock::text why;
	bool read = animation::wiring_read ( letters, stock::text ( letters ).size ( ), made, why );

	return report.expect ( read, read ? "the rig reads" : why.get ( ) );

}

void tests::wiring_refused ( check& report, const char* letters, const char* wanted ) {

	animation::wiring made;
	stock::text why;
	bool read = animation::wiring_read ( letters, stock::text ( letters ).size ( ), made, why );

	report.expect ( !read && why == wanted, read ? wanted : why.get ( ) );

}

void tests::rig_graphs_read_write_and_refuse ( check& report ) {

	animation::wiring made;
	animation::wiring again;
	stock::text first;
	stock::text second;

	if ( !wiring_open ( report, wiring_test_file, made ) )
		return;

	animation::wiring_write ( made, first );

	if ( wiring_open ( report, first.get ( ), again ) )
		animation::wiring_write ( again, second );

	report.expect ( first == second && again.nodes.count ( ) == 5 && again.controls.count ( ) == 1, "a rig written and read again writes the same bytes" );
	wiring_refused ( report, "{ \"nodes\": [ { \"name\": \"a\", \"kind\": \"add\", \"a\": \"b\" }, { \"name\": \"b\", \"kind\": \"time\" } ] }", "a of node a takes b, which is no control and no earlier node" );
	wiring_refused ( report, "{ \"nodes\": [ { \"name\": \"a\", \"kind\": \"time\" }, { \"name\": \"a\", \"kind\": \"time\" } ] }", "the rig already has something named a" );
	wiring_refused ( report, "{ \"nodes\": [ { \"name\": \"a\", \"kind\": \"wobble\" } ] }", "node a has no kind a rig knows" );
	wiring_refused ( report, "{ \"controls\": [ { \"name\": \"a\", \"value\": 3 } ] }", "control a needs a least below its most and a value between them" );
	wiring_refused ( report, "{ \"nodes\": [ { \"name\": \"a.x\", \"kind\": \"time\" } ] }", "a.x has a dot, which picks a part of a value" );
	wiring_refused ( report, "{ \"nodes\": [ { \"name\": \"a\", \"kind\": \"length\", \"value\": [ 1, 2 ] } ] }", "value of node a is not a number, three or four numbers, or a name" );

}

void tests::rig_graphs_work_out_values_in_order ( check& report ) {

	models::model model;
	animation::skeleton bones;
	animation::pose posed;
	animation::wiring made;
	stock::list < animation::wiring_value > values;
	const float controls [ 1 ] = { 0.25f };
	const char* file =
		"{ \"controls\": [ { \"name\": \"c\" } ], \"nodes\": [ "
		"{ \"name\": \"wave\", \"kind\": \"sine\", \"value\": \"c\" }, "
		"{ \"name\": \"sum\", \"kind\": \"add\", \"a\": [ 1, 2, 3 ], \"b\": \"wave\" }, "
		"{ \"name\": \"part\", \"kind\": \"subtract\", \"a\": \"sum.z\", \"b\": 1 }, "
		"{ \"name\": \"spin\", \"kind\": \"angle\", \"axis\": [ 0, 1, 0 ], \"degrees\": 90 }, "
		"{ \"name\": \"swung\", \"kind\": \"turned\", \"value\": [ 0, 0, 2 ], \"by\": \"spin\" }, "
		"{ \"name\": \"far\", \"kind\": \"length\", \"value\": \"swung\" }, "
		"{ \"name\": \"ranged\", \"kind\": \"remap\", \"value\": \"c\", \"from\": 0, \"to\": 0.5, \"into\": 10, \"onto\": 20 }, "
		"{ \"name\": \"clock\", \"kind\": \"time\" } ] }";

	if ( !limbs_humanoid ( report, model, bones ) || !wiring_open ( report, file, made ) )
		return;

	animation::skeletons_rest ( bones, posed );

	uint64_t before = animation::skeletons_pose_hash ( posed );

	animation::wiring_run ( made, bones, controls, 7.5f, 1.0f, posed, values );

	if ( !report.expect ( values.count ( ) == 8, "every node has a value" ) )
		return;

	report.expect ( stock::abs ( values [ 0 ].whole [ 0 ] - 1.0f ) < 0.0001f, "a quarter of a wave is at its top" );
	report.expect ( stock::abs ( values [ 1 ].whole [ 0 ] - 2.0f ) < 0.0001f && stock::abs ( values [ 1 ].whole [ 2 ] - 4.0f ) < 0.0001f, "a number goes into every part of the vector it is added to" );
	report.expect ( stock::abs ( values [ 2 ].whole [ 1 ] - 3.0f ) < 0.0001f, "a part of a value can be taken by itself" );
	report.expect ( stock::abs ( values [ 4 ].whole [ 0 ] - 2.0f ) < 0.0001f && stock::abs ( values [ 4 ].whole [ 2 ] ) < 0.0001f, "a quarter turn about y takes z to x" );
	report.expect ( stock::abs ( values [ 5 ].whole [ 0 ] - 2.0f ) < 0.0001f, "and keeps its length" );
	report.expect ( stock::abs ( values [ 6 ].whole [ 0 ] - 15.0f ) < 0.0001f && values [ 7 ].whole [ 0 ] == 7.5f, "half of one range is half of the other, and time is the time given" );
	report.expect ( animation::skeletons_pose_hash ( posed ) == before, "nodes that only work out values leave the pose alone" );

}

void tests::rig_graphs_pose_joints_from_their_controls ( check& report ) {

	models::model model;
	animation::skeleton bones;
	animation::pose rest;
	animation::pose posed;
	animation::wiring made;
	stock::list < animation::wiring_value > values;
	stock::text why;
	float control = 1.0f;

	if ( !limbs_humanoid ( report, model, bones ) || !wiring_open ( report, wiring_test_file, made ) )
		return;

	made.nodes [ 0 ].joint = bones.joints [ FIGURE_FOOT_L ].name;
	made.nodes [ 3 ].joint = bones.joints [ FIGURE_HIPS ].name;
	made.nodes [ 4 ].joint = bones.joints [ FIGURE_FOOT_L ].name;
	report.expect ( !animation::wiring_missing ( made, bones, why ), "every joint the rig names is in the model" );
	animation::skeletons_rest ( bones, rest );
	posed = rest;
	animation::wiring_run ( made, bones, &control, 0.0f, 1.0f, posed, values );

	stock::vector3 sunk = limbs_place ( bones, posed, FIGURE_HIPS ) - limbs_place ( bones, rest, FIGURE_HIPS );

	report.expect ( stock::length ( sunk - stock::vector3 { 0.0f, -0.2f, 0.0f } ) < 0.0001f, "the control lowers the hips by 0.2 m" );
	report.expect ( stock::length ( limbs_place ( bones, posed, FIGURE_FOOT_L ) - limbs_place ( bones, rest, FIGURE_FOOT_L ) ) < 0.001f, "the leg bends so the foot stays where it stood" );
	report.expect ( stock::length ( limbs_place ( bones, posed, FIGURE_FOOT_R ) - limbs_place ( bones, rest, FIGURE_FOOT_R ) ) > 0.19f, "the other foot, with nothing to hold it, goes down with the hips" );
	posed = rest;
	animation::wiring_run ( made, bones, &control, 0.0f, 0.0f, posed, values );
	report.expect ( animation::skeletons_pose_hash ( posed ) == animation::skeletons_pose_hash ( rest ), "with no weight the rig leaves the pose alone to the bit" );
	made.nodes [ 3 ].joint = stock::text ( "Tail" );
	report.expect ( animation::wiring_missing ( made, bones, why ) && why == "node hips names a joint the model does not have: Tail", "a joint the model does not have is named" );
	animation::wiring_run ( made, bones, &control, 0.0f, 1.0f, posed, values );
	report.expect ( values.count ( ) == 5 && animation::skeletons_pose_hash ( posed ) != 0, "and the other nodes go on working" );

}

void tests::wiring_tests ( suite& into ) {

	into.add ( "rig_graphs_read_write_and_refuse", rig_graphs_read_write_and_refuse );
	into.add ( "rig_graphs_work_out_values_in_order", rig_graphs_work_out_values_in_order );
	into.add ( "rig_graphs_pose_joints_from_their_controls", rig_graphs_pose_joints_from_their_controls );

}