#pragma once

#include "cblox/QuatTransformation.pb.h"

class SubmapProto {
public:
	unsigned int id = 1;

	unsigned int num_blocks = 2;

	QuatTransformationProto transform;

	unsigned int num_esdf_blocks = 4;
};
