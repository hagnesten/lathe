#include "tests/captured_layouts/captured_layouts.h"

constinit const char* const tests::captured_layouts = R"(vector2 value tick size 8 align 4 layout d8767602fd2c4915 defaults 73897decaa459fa1
	x float32 at 0 count 1
	y float32 at 4 count 1
vector3 value tick size 12 align 4 layout 5cba55ecd19e1f15 defaults 2900cfa1876ce624
	x float32 at 0 count 1
	y float32 at 4 count 1
	z float32 at 8 count 1
vector4 value tick size 16 align 4 layout 6a67bed62c022fd6 defaults 04ba5992e59b2ebb
	x float32 at 0 count 1
	y float32 at 4 count 1
	z float32 at 8 count 1
	w float32 at 12 count 1
quaternion value tick size 16 align 4 layout 6a67bed62c022fd6 defaults c76a181354ec4ae4
	x float32 at 0 count 1
	y float32 at 4 count 1
	z float32 at 8 count 1
	w float32 at 12 count 1
vector2d value tick size 16 align 8 layout a03f74bd01dd459a defaults 04ba5992e59b2ebb
	x float64 at 0 count 1
	y float64 at 8 count 1
vector3d value tick size 24 align 8 layout 4f10edcde89dd01a defaults 1ffe807f2bea0390
	x float64 at 0 count 1
	y float64 at 8 count 1
	z float64 at 16 count 1
gradient value tick size 164 align 4 layout 04671f01958add72 defaults 7a71731c8cc15b87
	keys uint32 at 0 count 1
	at float32 at 4 count 8
	colors vector4 at 36 count 8
input_event value tick size 20 align 4 layout 05d7be57a0e39061 defaults 34dcfb73c41e388b
	action uint32 at 0 count 1
	down uint32 at 4 count 1
	fraction float32 at 8 count 1
	look vector2 at 12 count 1
parent component tick size 16 align 8 layout 064dc2dcf4bebe55 defaults 04ba5992e59b2ebb
	entity entity at 0 count 1
	order int32 at 8 count 1
children component tick size 8 align 8 layout b7baf7abd87c7d26 defaults 73897decaa459fa1 handles
	list buffer at 0 count 1
position component tick size 24 align 8 layout 7470c2e46bd04a72 defaults 1ffe807f2bea0390 replicated
	value vector3d at 0 count 1 step 0.001
rotation component tick size 16 align 4 layout f3e64912d448b77a defaults c76a181354ec4ae4 replicated
	value quaternion at 0 count 1
scale component tick size 12 align 4 layout 3f97b55a17bdbb50 defaults 04695fa7a20cbe70 replicated
	value vector3 at 0 count 1
position_2d component tick size 16 align 8 layout 244e35086ad49c1c defaults 04ba5992e59b2ebb replicated
	value vector2d at 0 count 1 step 0.001
rotation_2d component tick size 4 align 4 layout 6ca12b344fce6c19 defaults 941fe03b4d1f572a replicated
	angle float32 at 0 count 1 step 0.0001
scale_2d component tick size 8 align 4 layout f8f25db4aaac915d defaults 532a78e2fc1d29bc replicated
	value vector2 at 0 count 1
world_transform component frame size 56 align 8 layout 16d062fba3c7ba05 defaults 19ec6507897b5d3d
	position vector3d at 0 count 1
	rotation quaternion at 24 count 1
	scale vector3 at 40 count 1
tick resource tick size 24 align 8 layout 89fa9d01b144e993 defaults 1c0d50543898e085
	step float64 at 0 count 1
	number int64 at 8 count 1
	rate int32 at 16 count 1
input resource tick size 188 align 4 layout fc0e7da2bf960928 defaults 302362029e281969
	move vector2 at 0 count 1
	look vector2 at 8 count 1
	buttons uint32 at 16 count 1
	pressed uint32 at 20 count 1
	event_count uint32 at 24 count 1
	events input_event at 28 count 8
scene_entry component tick size 16 align 8 layout 7bea02f2851113da defaults 04ba5992e59b2ebb
	id uint64 at 0 count 1
	scene uint32 at 8 count 1
pattern_member component tick size 32 align 8 layout d805bbf634920937 defaults c5bbce6602d21561 handles
	pattern uint64 at 0 count 1
	source uint64 at 8 count 1
	instance uint64 at 16 count 1
	overrides text at 24 count 1
view resource frame size 24 align 8 layout aafff33465b743d1 defaults 1ffe807f2bea0390
	width int32 at 0 count 1
	height int32 at 4 count 1
	blend float32 at 8 count 1
	time float64 at 16 count 1
shape_2d component tick size 20 align 4 layout 60acbdecd8cfdaed defaults f1d360bc7cfd7a02
	kind uint32 at 0 count 1 "box" "circle"
	color vector4 at 4 count 1 color
camera_2d component tick size 24 align 4 layout f2001d659e853b8c defaults 1ab2fe6bb985013b
	height float32 at 0 count 1
	background vector4 at 4 count 1 color
	pixels float32 at 20 count 1
name component tick size 8 align 8 layout a56c3056e682d122 defaults 73897decaa459fa1 handles
	value text at 0 count 1
mesh_3d component tick size 28 align 4 layout 444fe1b9b708c478 defaults f55d55b491ccca69
	shape uint32 at 0 count 1 "cube" "sphere" "plane" "cylinder" "cone"
	color vector4 at 4 count 1 color
	metal float32 at 20 count 1
	rough float32 at 24 count 1
camera_3d component tick size 28 align 4 layout 700d66a796be7808 defaults c7cf9bfc8e379952
	field_y float32 at 0 count 1
	near float32 at 4 count 1
	far float32 at 8 count 1
	background vector4 at 12 count 1 color
light_3d component tick size 40 align 4 layout 7c1ca4ad83453e8b defaults 7016db9a3c69883c
	kind uint32 at 0 count 1 "sun" "point" "spot"
	color vector4 at 4 count 1 color
	intensity float32 at 20 count 1
	range float32 at 24 count 1
	cone float32 at 28 count 1
	inner float32 at 32 count 1
	shadows boolean at 36 count 1
model_3d component tick size 8 align 8 layout 21f5bf258100700b defaults 73897decaa459fa1 handles
	path text at 0 count 1 asset 2
animation_3d component tick size 24 align 8 layout 11100f800fa0cb7f defaults 4b9ee62ca4374db2 handles
	clip text at 0 count 1
	time float32 at 8 count 1
	speed float32 at 12 count 1
	start float32 at 16 count 1
	loop boolean at 20 count 1
	playing boolean at 21 count 1
post_3d component tick size 32 align 4 layout e1269d1245fd2b75 defaults 88ede3ea99830e5e
	exposure float32 at 0 count 1
	tone uint32 at 4 count 1 "none" "neutral" "filmic"
	bloom float32 at 8 count 1
	bloom_threshold float32 at 12 count 1
	vignette float32 at 16 count 1
	saturation float32 at 20 count 1
	contrast float32 at 24 count 1
	smoothing float32 at 28 count 1
sky_3d component tick size 72 align 8 layout 2eb9b2076a9413d6 defaults 02f486c41306faf1 handles
	top vector4 at 0 count 1 color
	horizon vector4 at 16 count 1 color
	ground vector4 at 32 count 1 color
	intensity float32 at 48 count 1
	sun_size float32 at 52 count 1
	light float32 at 56 count 1
	turn float32 at 60 count 1
	picture text at 64 count 1 asset 1
sprite_3d component tick size 56 align 8 layout 652be893d9f0ffb6 defaults 342c67ad46d93055 handles
	picture text at 0 count 1 asset 1
	color vector4 at 8 count 1 color
	size vector2 at 24 count 1
	pivot vector2 at 32 count 1
	facing uint32 at 40 count 1 "flat" "camera" "upright"
	cutout float32 at 44 count 1
	shadows boolean at 48 count 1
sound_3d component tick size 40 align 8 layout eb717c7ebad74443 defaults 5fc68c68e15ea0e8 handles
	clip text at 0 count 1 asset 3
	volume float32 at 8 count 1
	pitch float32 at 12 count 1
	near float32 at 16 count 1
	far float32 at 20 count 1
	loop boolean at 24 count 1
	playing boolean at 25 count 1
	bus text at 32 count 1
particles_3d component tick size 248 align 8 layout a3efb614c9d3f027 defaults 66229e54cbfb35e5 handles
	picture text at 0 count 1 asset 1
	start vector4 at 8 count 1 color
	end vector4 at 24 count 1 color
	size_start float32 at 40 count 1
	size_end float32 at 44 count 1
	rate float32 at 48 count 1
	life float32 at 52 count 1
	speed float32 at 56 count 1
	spread float32 at 60 count 1
	gravity float32 at 64 count 1
	blend uint32 at 68 count 1 "alpha" "add"
	most uint32 at 72 count 1
	playing boolean at 76 count 1
	color_over_life gradient at 80 count 1
sprite_2d component tick size 64 align 8 layout a91d8ed10c998b07 defaults b28ba353f0a37786 handles
	picture text at 0 count 1 asset 1
	color vector4 at 8 count 1 color
	size vector2 at 24 count 1
	pivot vector2 at 32 count 1
	frame uint32 at 40 count 1
	columns uint32 at 44 count 1
	rows uint32 at 48 count 1
	flip_x boolean at 52 count 1
	flip_y boolean at 53 count 1
	smooth boolean at 54 count 1
	normals text at 56 count 1 asset 1
flipbook component tick size 20 align 4 layout b8d804ecd3534e4e defaults a2d03893db846e9d
	first uint32 at 0 count 1
	count uint32 at 4 count 1
	rate float32 at 8 count 1
	time float32 at 12 count 1
	loop boolean at 16 count 1
	playing boolean at 17 count 1
rigid_body_3d component tick size 52 align 4 layout 9e4f0d0855865740 defaults 4f2e035e667570c6
	kind uint32 at 0 count 1 "dynamic" "kinematic" "static"
	mass float32 at 4 count 1
	linear_damping float32 at 8 count 1
	angular_damping float32 at 12 count 1
	gravity_scale float32 at 16 count 1
	velocity vector3 at 20 count 1
	angular_velocity vector3 at 32 count 1
	sleep_time float32 at 44 count 1
	can_sleep boolean at 48 count 1
	asleep boolean at 49 count 1
	lock_rotation boolean at 50 count 1
collider_3d component tick size 72 align 8 layout 6ebb88a85bf82300 defaults d794e75eed8aa103 handles
	shape uint32 at 0 count 1 "box" "sphere" "capsule" "cylinder" "cone" "model" "wrap"
	size vector3 at 4 count 1
	radius float32 at 16 count 1
	height float32 at 20 count 1
	center vector3 at 24 count 1
	friction float32 at 36 count 1
	bounce float32 at 40 count 1
	layer uint32 at 44 count 1
	sensor boolean at 48 count 1
	surface text at 56 count 1
	model text at 64 count 1
rigid_body_2d component tick size 40 align 4 layout 663a82de3d58d26a defaults db94ab20a76422c7
	kind uint32 at 0 count 1 "dynamic" "kinematic" "static"
	mass float32 at 4 count 1
	linear_damping float32 at 8 count 1
	angular_damping float32 at 12 count 1
	gravity_scale float32 at 16 count 1
	velocity vector2 at 20 count 1
	angular_velocity float32 at 28 count 1
	sleep_time float32 at 32 count 1
	can_sleep boolean at 36 count 1
	asleep boolean at 37 count 1
	lock_rotation boolean at 38 count 1
collider_2d component tick size 56 align 8 layout 70b8474a58c545d9 defaults 27cfabd23eb514a0 handles
	shape uint32 at 0 count 1 "box" "circle" "capsule"
	size vector2 at 4 count 1
	radius float32 at 12 count 1
	height float32 at 16 count 1
	center vector2 at 20 count 1
	friction float32 at 28 count 1
	bounce float32 at 32 count 1
	layer uint32 at 36 count 1
	sensor boolean at 40 count 1
	surface text at 48 count 1
collision_3d event tick size 56 align 8 layout 2513122fd5496597 defaults c8a1a42fb41166f2
	a entity at 0 count 1
	b entity at 8 count 1
	point vector3 at 16 count 1
	normal vector3 at 28 count 1
	speed float32 at 40 count 1
	sliding float32 at 44 count 1
	kind uint32 at 48 count 1 "begin" "end"
	sensor boolean at 52 count 1
collision_2d event tick size 48 align 8 layout 5eb780026ec61518 defaults e0d38cccb4541a18
	a entity at 0 count 1
	b entity at 8 count 1
	point vector2 at 16 count 1
	normal vector2 at 24 count 1
	speed float32 at 32 count 1
	sliding float32 at 36 count 1
	kind uint32 at 40 count 1 "begin" "end"
	sensor boolean at 44 count 1
physics_settings resource tick size 152 align 4 layout 24e01f32c111b2ca defaults 79c89baefcc82661
	gravity vector3 at 0 count 1
	gravity_2d vector2 at 12 count 1
	substeps int32 at 20 count 1
	layers uint32 at 24 count 32
physics_state resource tick size 32 align 8 layout 81a3a4a7105b0e3d defaults c5bbce6602d21561 handles
	contacts_3d buffer at 0 count 1
	contacts_2d buffer at 8 count 1
	joints_3d buffer at 16 count 1
	joints_2d buffer at 24 count 1
joint_3d component tick size 136 align 8 layout 29aa6175bcc9aa31 defaults 9df85f731513644e
	body entity at 0 count 1
	to entity at 8 count 1
	kind uint32 at 16 count 1 "fixed" "hinge" "slider" "ball" "distance" "spring" "cone" "pull" "gear" "wheel" "per_axis"
	anchor vector3 at 20 count 1
	axis vector3 at 32 count 1
	side vector3 at 44 count 1
	far_end vector3 at 56 count 1
	collide boolean at 68 count 1
	limited boolean at 69 count 1
	motor boolean at 70 count 1
	broken boolean at 71 count 1
	lower float32 at 72 count 1
	upper float32 at 76 count 1
	swing vector2 at 80 count 1
	motor_speed float32 at 88 count 1
	motor_strength float32 at 92 count 1
	length float32 at 96 count 1
	hertz float32 at 100 count 1
	damping float32 at 104 count 1
	teeth vector2 at 108 count 1
	strength float32 at 116 count 1
	turn_strength float32 at 120 count 1
	force float32 at 124 count 1
	torque float32 at 128 count 1
	moved float32 at 132 count 1
joint_2d component tick size 104 align 8 layout dd947a51143eb9ca defaults f580822912e5c866
	body entity at 0 count 1
	to entity at 8 count 1
	kind uint32 at 16 count 1 "fixed" "pin" "slider" "distance" "spring" "gear" "wheel"
	anchor vector2 at 20 count 1
	axis vector2 at 28 count 1
	far_end vector2 at 36 count 1
	collide boolean at 44 count 1
	limited boolean at 45 count 1
	motor boolean at 46 count 1
	broken boolean at 47 count 1
	lower float32 at 48 count 1
	upper float32 at 52 count 1
	motor_speed float32 at 56 count 1
	motor_strength float32 at 60 count 1
	length float32 at 64 count 1
	hertz float32 at 68 count 1
	damping float32 at 72 count 1
	teeth vector2 at 76 count 1
	strength float32 at 84 count 1
	turn_strength float32 at 88 count 1
	force float32 at 92 count 1
	torque float32 at 96 count 1
	moved float32 at 100 count 1
joint_axes_3d component tick size 96 align 4 layout 6fe5f8bd1f4f59c6 defaults af56e62e99c98a5d
	move_side uint32 at 0 count 1 "loose" "ranged" "held"
	move_across uint32 at 4 count 1 "loose" "ranged" "held"
	move_along uint32 at 8 count 1 "loose" "ranged" "held"
	turn_side uint32 at 12 count 1 "loose" "ranged" "held"
	turn_across uint32 at 16 count 1 "loose" "ranged" "held"
	turn_along uint32 at 20 count 1 "loose" "ranged" "held"
	lower vector3 at 24 count 1
	upper vector3 at 36 count 1
	target vector3 at 48 count 1
	hertz vector3 at 60 count 1
	damping vector3 at 72 count 1
	strength vector3 at 84 count 1
joint_pose_3d component tick size 40 align 4 layout 5e81fce2eb5fc5c4 defaults 36aa7c74b043cd66
	target quaternion at 0 count 1
	spin vector3 at 16 count 1
	hertz float32 at 28 count 1
	damping float32 at 32 count 1
	strength float32 at 36 count 1
joint_break event tick size 16 align 8 layout d72fd51d6856e5c8 defaults 04ba5992e59b2ebb
	joint entity at 0 count 1
	force float32 at 8 count 1
	torque float32 at 12 count 1
walker_order value tick size 20 align 4 layout a3e9c6b68706854c defaults 34dcfb73c41e388b
	wish vector3 at 0 count 1
	at float32 at 12 count 1
	keys uint32 at 16 count 1
walker component tick size 344 align 8 layout 419a0ba9f5081abf defaults 0412da597ec025f9
	radius float32 at 0 count 1
	height float32 at 4 count 1
	crouch_height float32 at 8 count 1
	step float32 at 12 count 1
	slope float32 at 16 count 1
	speed float32 at 20 count 1
	crouch_speed float32 at 24 count 1
	acceleration float32 at 28 count 1
	braking float32 at 32 count 1
	air_acceleration float32 at 36 count 1
	jump_height float32 at 40 count 1
	late_jump float32 at 44 count 1
	early_jump float32 at 48 count 1
	gravity_scale float32 at 52 count 1
	mass float32 at 56 count 1
	layers uint32 at 60 count 1
	wish vector3 at 64 count 1
	jump boolean at 76 count 1
	crouch boolean at 77 count 1
	grounded boolean at 78 count 1
	crouched boolean at 79 count 1
	order_count uint32 at 80 count 1
	orders walker_order at 84 count 9
	jumped boolean at 264 count 1
	velocity vector3d at 272 count 1
	in_air float64 at 296 count 1
	jump_asked float64 at 304 count 1
	stands_on entity at 312 count 1
	stands_at vector3 at 320 count 1
	ground vector3 at 332 count 1
walker_event event tick size 56 align 8 layout 3276d5efe597eeeb defaults c8a1a42fb41166f2
	walker entity at 0 count 1
	other entity at 8 count 1
	point vector3 at 16 count 1
	normal vector3 at 28 count 1
	speed float32 at 40 count 1
	fraction float32 at 44 count 1
	kind uint32 at 48 count 1 "left" "jumped" "landed" "bumped"
thrown component tick size 88 align 8 layout 6d1da72cf5cf4e98 defaults 45232dd9bc3457d4
	velocity vector3d at 0 count 1
	spin vector3 at 24 count 1
	moment float32 at 36 count 1
	radius float32 at 40 count 1
	gravity_scale float32 at 44 count 1
	bounce float32 at 48 count 1
	friction float32 at 52 count 1
	rest_speed float32 at 56 count 1
	layers uint32 at 60 count 1
	thrower entity at 64 count 1
	ground vector3 at 72 count 1
	sliding boolean at 84 count 1
	resting boolean at 85 count 1
thrown_event event tick size 56 align 8 layout 3695c418527641b6 defaults c8a1a42fb41166f2
	thrown entity at 0 count 1
	other entity at 8 count 1
	point vector3 at 16 count 1
	normal vector3 at 28 count 1
	speed float32 at 40 count 1
	fraction float32 at 44 count 1
	rested boolean at 48 count 1
tile_map_2d component tick size 64 align 8 layout e1d429df0c6e45e7 defaults de4740e546b19938 handles
	picture text at 0 count 1 asset 1
	cells buffer at 8 count 1
	color vector4 at 16 count 1 color
	cell vector2 at 32 count 1
	columns uint32 at 40 count 1
	rows uint32 at 44 count 1
	width uint32 at 48 count 1
	height uint32 at 52 count 1
	smooth boolean at 56 count 1
	solid boolean at 57 count 1
	layer uint32 at 60 count 1
light_2d component tick size 36 align 4 layout 7b0f5804c53c0aee defaults 1996803d65c35125
	kind uint32 at 0 count 1 "point" "global"
	color vector4 at 4 count 1 color
	intensity float32 at 20 count 1
	radius float32 at 24 count 1
	shadows boolean at 28 count 1
	height float32 at 32 count 1
object_2d component tick size 40 align 8 layout dc18b9f34458d67b defaults 4176772a685f5854 handles
	kind text at 0 count 1
	properties text at 8 count 1
	points buffer at 16 count 1
	size vector2 at 24 count 1
	shape uint32 at 32 count 1 "rectangle" "ellipse" "point" "polygon" "polyline" "tile" "text"
nav_mesh_3d component tick size 48 align 8 layout 17af5a6c0bb72619 defaults ca2b9588366ac148 handles
	agent_radius float32 at 0 count 1
	agent_height float32 at 4 count 1
	climb float32 at 8 count 1
	slope float32 at 12 count 1
	cell_size float32 at 16 count 1
	tile_cells int32 at 20 count 1
	from uint32 at 24 count 1 "scene" "children"
	layers uint32 at 28 count 1
	built uint64 at 32 count 1
	baked buffer at 40 count 1
nav_agent_3d component tick size 88 align 8 layout 94a2df4264996116 defaults fab3333e2b71d11d handles
	target vector3 at 0 count 1
	going boolean at 12 count 1
	face boolean at 13 count 1
	speed float32 at 16 count 1
	acceleration float32 at 20 count 1
	radius float32 at 24 count 1
	height float32 at 28 count 1
	stopping float32 at 32 count 1
	lift float32 at 36 count 1
	state uint32 at 40 count 1 "idle" "moving" "arrived" "blocked"
	corner int32 at 44 count 1
	velocity vector3 at 48 count 1
	planned vector3 at 60 count 1
	mesh entity at 72 count 1
	path buffer at 80 count 1
nav_area_3d component tick size 20 align 4 layout 5166a99ac0d8e3b0 defaults 70b5a7bfd17f1835
	size vector3 at 0 count 1
	cost float32 at 12 count 1
	blocked boolean at 16 count 1
nav_link_3d component tick size 20 align 4 layout a1c27eb92e285a74 defaults 65285ae71ca4f1ea
	end vector3 at 0 count 1
	cost float32 at 12 count 1
	both_ways boolean at 16 count 1
bone_2d component tick size 24 align 4 layout 4fc5c48844df1af3 defaults 29869e3b4f064bff
	length float32 at 0 count 1
	rest_position vector2 at 4 count 1
	rest_angle float32 at 12 count 1
	rest_scale vector2 at 16 count 1
skin_2d component tick size 88 align 8 layout ac2e518b0d8a04af defaults bd664372c0cc071f handles
	bones entity at 0 count 8
	weights buffer at 64 count 1
	binds buffer at 72 count 1
	columns uint32 at 80 count 1
	rows uint32 at 84 count 1
ik_2d component tick size 32 align 8 layout 431d6761c78457c8 defaults af0a036e04b02f8b
	target entity at 0 count 1
	kind uint32 at 8 count 1 "two_bone" "ccd"
	chain uint32 at 12 count 1
	iterations uint32 at 16 count 1
	weight float32 at 20 count 1
	order int32 at 24 count 1
	flip boolean at 28 count 1
clip_2d component tick size 32 align 8 layout f6133d9533cfd8a8 defaults a1f63dc62e704770 handles
	tracks buffer at 0 count 1
	names text at 8 count 1
	length float32 at 16 count 1
	rate float32 at 20 count 1
	loop boolean at 24 count 1
animator_2d component tick size 40 align 8 layout 7d8ea341fbd19ae8 defaults 1330c45dfe43b0ee
	clip entity at 0 count 1
	next entity at 8 count 1
	time float32 at 16 count 1
	speed float32 at 20 count 1
	next_time float32 at 24 count 1
	fade float32 at 28 count 1
	faded float32 at 32 count 1
	playing boolean at 36 count 1
animation_event_2d event tick size 24 align 8 layout bcf82b626f8ec958 defaults 1ffe807f2bea0390
	who entity at 0 count 1
	clip entity at 8 count 1
	key uint32 at 16 count 1
	time float32 at 20 count 1
net_entity component tick size 16 align 4 layout f47d8932a8970d4a defaults f23ec0daee9f23d0 replicated
	id uint32 at 0 count 1
	owner int32 at 4 count 1
	priority float32 at 8 count 1 kept
	distance float32 at 12 count 1 kept
net_input component tick size 188 align 4 layout fc0e7da2bf960928 defaults 302362029e281969
	move vector2 at 0 count 1
	look vector2 at 8 count 1
	buttons uint32 at 16 count 1
	pressed uint32 at 20 count 1
	event_count uint32 at 24 count 1
	events input_event at 28 count 8
network resource tick size 32 align 8 layout fac682ccd265cadc defaults 1680215e0824cc55
	slot int32 at 0 count 1
	role uint32 at 4 count 1
	server_tick int64 at 8 count 1
	rtt float32 at 16 count 1
	delay float32 at 20 count 1
	clients int32 at 24 count 1
	corrections uint32 at 28 count 1
net_peer event tick size 8 align 4 layout b90db1f973cc8540 defaults 73897decaa459fa1
	slot int32 at 0 count 1
	joined boolean at 4 count 1
skeleton_3d component tick size 40 align 8 layout e582f6138ce086be defaults 4176772a685f5854 handles
	pose buffer at 0 count 1
	before buffer at 8 count 1
	joints uint32 at 16 count 1
	weights uint32 at 20 count 1
	moved vector3 at 24 count 1
animator_3d component tick size 184 align 8 layout 540d993b23b97f77 defaults 4c97555e0ca35d36 handles
	machine text at 0 count 1
	clip text at 8 count 1
	next text at 16 count 1
	time float32 at 24 count 1
	speed float32 at 28 count 1
	next_time float32 at 32 count 1
	fade float32 at 36 count 1
	faded float32 at 40 count 1
	loop boolean at 44 count 1
	playing boolean at 45 count 1
	root_motion boolean at 46 count 1
	keys uint32 at 48 count 16
	values float32 at 112 count 16
	state buffer at 176 count 1
animation_event_3d event tick size 24 align 8 layout 6f13e8d587c8b15c defaults 1ffe807f2bea0390
	who entity at 0 count 1
	clip uint32 at 8 count 1
	key uint32 at 12 count 1
	time float32 at 16 count 1
ik_3d component tick size 112 align 8 layout f76c9ab0075a7903 defaults 8318534bf6343504 handles
	kind uint32 at 0 count 1 "two_bone" "aim" "look"
	joint text at 8 count 1
	target entity at 16 count 1
	offset vector3 at 24 count 1
	pole vector3 at 36 count 1
	axis vector3 at 48 count 1
	weight float32 at 60 count 1
	chain uint32 at 64 count 1
	weights float32 at 68 count 8
	limit float32 at 100 count 1
	order int32 at 104 count 1
feet_3d component tick size 56 align 8 layout 3146734e5fa27be1 defaults 8efdc427455dd761 handles
	left text at 0 count 1
	right text at 8 count 1
	height float32 at 16 count 1
	above float32 at 20 count 1
	reach float32 at 24 count 1
	layers uint32 at 28 count 1
	weight float32 at 32 count 1
	pole vector3 at 36 count 1
	hips boolean at 48 count 1
ragdoll_3d component tick size 64 align 8 layout f3b15a3377675e7a defaults a83b3c10e7867f4b handles
	active boolean at 0 count 1
	ragdolled boolean at 1 count 1
	recover float32 at 4 count 1
	faded float32 at 8 count 1
	mass float32 at 12 count 1
	layer uint32 at 16 count 1
	react float32 at 20 count 1
	stiffness float32 at 24 count 1
	damping float32 at 28 count 1
	description text at 32 count 1
	state buffer at 40 count 1
	back buffer at 48 count 1
	reaction buffer at 56 count 1
hit_3d event tick size 32 align 8 layout 373ec48c08a2e42f defaults c5bbce6602d21561
	who entity at 0 count 1
	point vector3 at 8 count 1
	impulse vector3 at 20 count 1
flatten_3d component tick size 80 align 8 layout da041b5e8f1dcfe7 defaults ac4d562f2baae004 handles
	turn float32 at 0 count 1
	step float32 at 4 count 1
	layers uint32 at 8 count 1
	meshes boolean at 12 count 1
	height float32 at 16 count 1
	ease float32 at 20 count 1
	follow entity at 24 count 1
	distance float32 at 32 count 1
	request int32 at 36 count 1
	turning float32 at 40 count 1
	from float32 at 44 count 1
	right vector3 at 48 count 1
	toward vector3 at 60 count 1
	contacts buffer at 72 count 1
plane_3d component tick size 28 align 4 layout b8b773d2e2e4312a defaults 8457abb401cc7543
	across vector3 at 0 count 1
	up vector3 at 12 count 1
	spin boolean at 24 count 1
handover_2d component tick size 40 align 8 layout d7be854d0c5e0476 defaults 66817733ec19e9a3
	leave float32 at 0 count 1
	reach float32 at 4 count 1
	back boolean at 8 count 1
	free boolean at 9 count 1
	away boolean at 10 count 1
	flattened boolean at 11 count 1
	side float32 at 12 count 1
	normal vector3 at 16 count 1
	depth float64 at 32 count 1
flat_3d component tick size 24 align 8 layout e4eda4e458da9925 defaults 311a88d5a8d9c344 handles
	thickness float32 at 0 count 1
	layers uint32 at 4 count 1
	relief text at 8 count 1 asset 1
	cutout float32 at 16 count 1
	shadows boolean at 20 count 1)";