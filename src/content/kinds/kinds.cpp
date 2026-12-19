#include "content/kinds/kinds.h"
#include "image/decoding/decoding.h"
#include "stock/strings/paths/paths.h"

content::asset_kind content::kinds_of ( const stock::text& path ) {

	const char* endings [ KINDS_ENDINGS ] = { "png", "jpg", "jpeg", "tga", "bmp", "hdr", "ase", "aseprite", "psd", "psb", "gltf", "glb", "obj", "fbx", "wav", "ogg", "ttf", "otf", "ttc", "tmx", "tmj", "tsx", "tsj", "ldtk", "ldtkl", "asset" };
	asset_kind kinds [ KINDS_ENDINGS ] = { asset_kind::PICTURE, asset_kind::PICTURE, asset_kind::PICTURE, asset_kind::PICTURE, asset_kind::PICTURE, asset_kind::PICTURE, asset_kind::PICTURE, asset_kind::PICTURE, asset_kind::PICTURE, asset_kind::PICTURE, asset_kind::MODEL, asset_kind::MODEL, asset_kind::MODEL, asset_kind::MODEL, asset_kind::SOUND, asset_kind::SOUND, asset_kind::FONT, asset_kind::FONT, asset_kind::FONT, asset_kind::MAP, asset_kind::MAP, asset_kind::MAP, asset_kind::MAP, asset_kind::MAP, asset_kind::MAP, asset_kind::NONE };
	stock::text file;
	stock::text part;

	image::decoding_split ( path, file, part );

	stock::text ending = stock::path_extension ( file );

	if ( ending.empty ( ) )
		return asset_kind::NONE;

	for ( int32_t i = 0; i < KINDS_ENDINGS; i++ )
		if ( stock::equal_folded ( ending.get ( ), endings [ i ] ) )
			return kinds [ i ];

	return asset_kind::NONE;

}

const char* content::kinds_name ( asset_kind kind ) {

	const char* names [ KINDS_COUNT ] = { "none", "picture", "model", "sound", "font", "map" };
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