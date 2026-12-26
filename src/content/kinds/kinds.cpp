#include "content/kinds/kinds.h"
#include "content/teaching/teaching.h"
#include "image/decoding/decoding.h"
#include "models/outfits/wearing/wearing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

const content::kind_ending content::kinds_endings [ KINDS_ENDINGS ] = {

	{ "png", asset_kind::PICTURE }, { "svg", asset_kind::PICTURE }, { "jpg", asset_kind::PICTURE }, { "jpeg", asset_kind::PICTURE }, { "tga", asset_kind::PICTURE }, { "bmp", asset_kind::PICTURE }, { "hdr", asset_kind::PICTURE }, { "exr", asset_kind::PICTURE }, { "webp", asset_kind::PICTURE }, { "gif", asset_kind::PICTURE }, { "dds", asset_kind::PICTURE }, { "ktx2", asset_kind::PICTURE }, { "ktx", asset_kind::PICTURE }, { "basis", asset_kind::PICTURE },
	{ "ase", asset_kind::PICTURE }, { "aseprite", asset_kind::PICTURE }, { "psd", asset_kind::PICTURE }, { "psb", asset_kind::PICTURE },
	{ "tif", asset_kind::PICTURE }, { "tiff", asset_kind::PICTURE }, { "iff", asset_kind::PICTURE }, { "ilbm", asset_kind::PICTURE }, { "lbm", asset_kind::PICTURE }, { "pcx", asset_kind::PICTURE }, { "pict", asset_kind::PICTURE }, { "pct", asset_kind::PICTURE }, { "pic", asset_kind::PICTURE },
	{ "gltf", asset_kind::MODEL }, { "glb", asset_kind::MODEL }, { "obj", asset_kind::MODEL }, { "fbx", asset_kind::MODEL }, { "outfit", asset_kind::MODEL }, { "tree", asset_kind::MODEL }, { "land", asset_kind::MODEL }, { "dae", asset_kind::MODEL }, { "3ds", asset_kind::MODEL }, { "dxf", asset_kind::MODEL }, { "step", asset_kind::MODEL }, { "stp", asset_kind::MODEL }, { "ifc", asset_kind::MODEL }, { "iges", asset_kind::MODEL }, { "igs", asset_kind::MODEL }, { "stl", asset_kind::MODEL }, { "ply", asset_kind::MODEL }, { "abc", asset_kind::MODEL }, { "vdb", asset_kind::MODEL }, { "usd", asset_kind::MODEL }, { "usda", asset_kind::MODEL }, { "usdc", asset_kind::MODEL }, { "usdz", asset_kind::MODEL }, { "blend", asset_kind::MODEL }, { "kiln", asset_kind::MODEL },
	{ "wav", asset_kind::SOUND }, { "ogg", asset_kind::SOUND }, { "oga", asset_kind::SOUND }, { "opus", asset_kind::SOUND }, { "flac", asset_kind::SOUND }, { "mp3", asset_kind::SOUND }, { "aif", asset_kind::SOUND }, { "aiff", asset_kind::SOUND }, { "aifc", asset_kind::SOUND }, { "sounds", asset_kind::SOUND }, { "tone", asset_kind::SOUND }, { "mid", asset_kind::SOUND }, { "midi", asset_kind::SOUND },
	{ "mod", asset_kind::SOUND }, { "s3m", asset_kind::SOUND }, { "xm", asset_kind::SOUND }, { "it", asset_kind::SOUND },
	{ "ttf", asset_kind::FONT }, { "otf", asset_kind::FONT }, { "ttc", asset_kind::FONT }, { "otc", asset_kind::FONT }, { "woff", asset_kind::FONT }, { "woff2", asset_kind::FONT },
	{ "tmx", asset_kind::MAP }, { "tmj", asset_kind::MAP }, { "tsx", asset_kind::MAP }, { "tsj", asset_kind::MAP }, { "tx", asset_kind::MAP }, { "tj", asset_kind::MAP }, { "ldtk", asset_kind::MAP }, { "ldtkl", asset_kind::MAP },
	{ "csv", asset_kind::TABLE }, { "tsv", asset_kind::TABLE },
	{ "cube", asset_kind::GRADE },
	{ "machine", asset_kind::MACHINE }, { "ragdoll", asset_kind::RAGDOLL }, { "rig", asset_kind::RIG }, { "rove", asset_kind::ROVE }, { "stances", asset_kind::STANCES }, { "material", asset_kind::MATERIAL }, { "ies", asset_kind::PROFILE },
	{ "take", asset_kind::TAKE }, { "film", asset_kind::FILM }, { "y4m", asset_kind::FILM }, { "webm", asset_kind::FILM }, { "mkv", asset_kind::FILM }, { "mp4", asset_kind::FILM }, { "m4v", asset_kind::FILM }, { "mov", asset_kind::FILM }, { "ivf", asset_kind::FILM },
	{ "tiles", asset_kind::TILES }, { "grains", asset_kind::GRAINS }, { "cels", asset_kind::CELS }, { "cells", asset_kind::CELLS },
	{ "spz", asset_kind::SPLATS }, { "sog", asset_kind::SPLATS }, { "las", asset_kind::SPLATS }, { "laz", asset_kind::SPLATS }, { "xyz", asset_kind::SPLATS }, { "pts", asset_kind::SPLATS },
	{ "r8", asset_kind::HEIGHTS }, { "r16", asset_kind::HEIGHTS }, { "r32", asset_kind::HEIGHTS }, { "raw", asset_kind::HEIGHTS }, { "hgt", asset_kind::HEIGHTS }, { "asc", asset_kind::HEIGHTS }

};

content::asset_kind content::kinds_built ( const stock::text& ending ) {

	for ( const kind_ending& one : kinds_endings )
		if ( stock::equal_folded ( ending.get ( ), one.ending ) )
			return one.kind;

	return asset_kind::NONE;

}

content::asset_kind content::kinds_of ( const stock::text& path ) {

	stock::text file;
	stock::text part;

	image::decoding_split ( models::outfits_bare ( path ), file, part );

	stock::text ending = stock::path_extension ( file );
	asset_kind built = kinds_built ( ending );

	return built != asset_kind::NONE ? built : teaching_kind ( ending );

}

stock::text content::kinds_patterns ( ) {

	stock::writer out;

	for ( const kind_ending& one : kinds_endings )
		out.add ( "*." ).add ( one.ending ).letter ( ';' );

	stock::list < taught_reader > taught;

	teaching_list ( taught );

	for ( const taught_reader& one : taught )
		out.add ( "*." ).add ( one.ending ).letter ( ';' );

	out.add ( "*.mtl" );

	return stock::text ( out.get ( ) );

}

stock::text content::kinds_patterns_of ( asset_kind kind, asset_kind other ) {

	stock::writer out;
	stock::list < taught_reader > taught;

	for ( const kind_ending& one : kinds_endings )
		if ( one.kind == kind || ( other != asset_kind::NONE && one.kind == other ) )
			out.add ( out.size ( ) > 0 ? ";*." : "*." ).add ( one.ending );

	teaching_list ( taught );

	for ( const taught_reader& one : taught )
		if ( one.kind == kind || ( other != asset_kind::NONE && one.kind == other ) )
			out.add ( out.size ( ) > 0 ? ";*." : "*." ).add ( one.ending );

	return out.take ( );

}

const char* content::kinds_name ( asset_kind kind ) {

	const char* names [ KINDS_COUNT ] = { "none", "picture", "model", "sound", "font", "map", "grade", "machine", "ragdoll", "rig", "rove", "stances", "material", "profile", "take", "table", "data", "tiles", "grains", "cels", "film", "cells", "splats", "heights" };
	int32_t at = static_cast < int32_t > ( kind );

	return at >= 0 && at < KINDS_COUNT ? names [ at ] : "none";

}

content::asset_kind content::kinds_named ( const char* letters, int32_t size ) {

	stock::text named ( letters ? letters : "", letters ? size : 0 );

	for ( int32_t i = 0; i < KINDS_COUNT; i++ )
		if ( named == kinds_name ( static_cast < asset_kind > ( i ) ) )
			return static_cast < asset_kind > ( i );

	return asset_kind::NONE;

}