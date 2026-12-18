#include "proof/areas/areas.h"
#include "proof/base_proof/base_proof.h"
#include "proof/codec_proof/codec_proof.h"
#include "proof/host_proof/host_proof.h"
#include "proof/sound_proof/sound_proof.h"
#include "proof/threads_proof/threads_proof.h"

void proof::areas_add ( suite& into ) {

	base_tests ( into );
	codec_tests ( into );
	host_tests ( into );
	sound_tests ( into );
	threads_tests ( into );

}