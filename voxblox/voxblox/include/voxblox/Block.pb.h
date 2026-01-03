#pragma once

class BlockProto {
 public:
  unsigned int voxels_per_side;
  double voxel_size;
  double origin_x;
  double origin_y;
  double origin_z;
  bool has_data;
  unsigned int voxel_data;
};
