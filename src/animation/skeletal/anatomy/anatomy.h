#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "animation/skeletal/faces/faces.h"
#include "animation/skeletal/fits/fits.h"
#include "animation/skeletal/skeletons/skeletons.h"

#define ANATOMY_HIPS 0
#define ANATOMY_NECK 1
#define ANATOMY_HEAD 2
#define ANATOMY_SIDES 3
#define ANATOMY_SHOULDER 0
#define ANATOMY_ARM 1
#define ANATOMY_FOREARM 2
#define ANATOMY_HAND 3
#define ANATOMY_THIGH 4
#define ANATOMY_SHIN 5
#define ANATOMY_FOOT 6
#define ANATOMY_TOE 7
#define ANATOMY_FINGERS 8
#define ANATOMY_FINGER_JOINTS 3
#define ANATOMY_SIDE_PARTS 23
#define ANATOMY_PARTS 49
#define ANATOMY_FILE_MOST 262144

namespace animation {

	struct anatomy {

		int32_t parts [ ANATOMY_PARTS ] = { };
		stock::list < int32_t > spine;
		stock::list < int32_t > partners;
		stock::list < stock::text > borrowed;
		stock::list < face_map > faces;
		stock::list < body_fit > fits;

	};

	struct anatomy_name {

		stock::text plain;
		int32_t side = 0;
		bool helper = false;

	};

	int32_t anatomy_part ( int32_t side, int32_t part );

	stock::text anatomy_part_name ( int32_t part );

	int32_t anatomy_part_find ( const char* name );

	int32_t anatomy_word_end ( const stock::text& name, int32_t at );

	stock::text anatomy_across ( const stock::text& name );

	anatomy_name anatomy_name_read ( const stock::text& name );

	int32_t anatomy_guess ( const anatomy_name& name, const anatomy& so_far );

	void anatomy_make ( const skeleton& bones, anatomy& out );

	void anatomy_pair ( const skeleton& bones, anatomy& of );

	void anatomy_finish ( const skeleton& bones, anatomy& of );

	bool anatomy_whole ( const anatomy& of, stock::text& missing );

	bool anatomy_read ( const char* letters, int32_t size, const skeleton& bones, anatomy& into, stock::text& why );

	void anatomy_borrows ( const char* letters, int32_t size, stock::list < stock::text >& out );

	void anatomy_write ( const anatomy& from, const skeleton& bones, stock::text& out );

}