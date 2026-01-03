cmake_minimum_required(VERSION 3.10)
project(voxblox VERSION 0.1.0 LANGUAGES CXX)

# C++ standard and compiler flags
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MACOSX_RPATH 0)
add_definitions(-Wall -Wextra)

# Windows-specific definitions
if(WIN32)
  add_definitions(-D_USE_MATH_DEFINES -DNOMINMAX)
endif()

# ============================================================================
# Dual-Mode Build: Support both catkin and standalone builds
# ============================================================================

find_package(catkin_simple QUIET)

if(catkin_simple_FOUND)
  # ========== ROS/Catkin Build ==========
  message(STATUS "Building voxblox with catkin")
  catkin_simple(ALL_DEPS_REQUIRED)

  ############
  # PROTOBUF #
  ############
  set(PROTO_DEFNS proto/voxblox/Block.proto
                  proto/voxblox/Layer.proto)
  set(BASE_PATH "proto")
  set(PROTOBUF_COMPILE_PYTHON true)

  PROTOBUF_CATKIN_GENERATE_CPP2(${BASE_PATH} PROTO_SRCS PROTO_HDRS ${PROTO_DEFNS})

else()
  # ========== Standalone Build (No ROS) ==========
  message(STATUS "Building voxblox standalone (no ROS)")

  # Find dependencies from 3rdparty/ or system
  # Eigen (try 3rdparty first, then system)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../3rdparty/include/Eigen")
    set(EIGEN3_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../3rdparty/include")
    message(STATUS "Using Eigen from 3rdparty/")
  elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../eigen")
    set(EIGEN3_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../eigen")
    message(STATUS "Using Eigen from ../eigen")
  else()
    find_package(Eigen3 REQUIRED)
    set(EIGEN3_INCLUDE_DIR ${EIGEN3_INCLUDE_DIR})
    message(STATUS "Using system Eigen")
  endif()

  # Protobuf (try 3rdparty first, then system)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../3rdparty/lib/libprotobuf.lib" OR
     EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../3rdparty/lib/libprotobuf.a")
    set(Protobuf_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../3rdparty/include")
    if(WIN32)
      set(Protobuf_LIBRARIES "${CMAKE_CURRENT_SOURCE_DIR}/../../3rdparty/lib/libprotobuf.lib")
      set(Protobuf_PROTOC_EXECUTABLE "${CMAKE_CURRENT_SOURCE_DIR}/../../3rdparty/bin/protoc.exe")
    else()
      set(Protobuf_LIBRARIES "${CMAKE_CURRENT_SOURCE_DIR}/../../3rdparty/lib/libprotobuf.a")
      set(Protobuf_PROTOC_EXECUTABLE "${CMAKE_CURRENT_SOURCE_DIR}/../../3rdparty/bin/protoc")
    endif()
    message(STATUS "Using Protobuf from 3rdparty/")
  else()
    find_package(Protobuf REQUIRED)
    message(STATUS "Using system Protobuf")
  endif()
  include(FindProtobuf)

  # glog (try 3rdparty first, then system)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../3rdparty/lib/glog.lib" OR
     EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../3rdparty/lib/libglog.a")
    set(GLOG_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/../../3rdparty/include")
    if(WIN32)
      set(GLOG_LIBRARIES "${CMAKE_CURRENT_SOURCE_DIR}/../../3rdparty/lib/glog.lib")
      add_definitions(-DGLOG_USE_GLOG_EXPORT)
    else()
      set(GLOG_LIBRARIES "${CMAKE_CURRENT_SOURCE_DIR}/../../3rdparty/lib/libglog.a")
    endif()
    message(STATUS "Using glog from 3rdparty/")
  else()
    find_package(Glog REQUIRED)
    message(STATUS "Using system glog")
  endif()

  # minkindr (include directory)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../minkindr/include")
    set(MINKINDR_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/../../minkindr/include")
    message(STATUS "Using minkindr from ../../minkindr")
  elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../minkindr/include")
    set(MINKINDR_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/../minkindr/include")
    message(STATUS "Using minkindr from ../minkindr")
  else()
    message(WARNING "minkindr not found in expected locations, trying find_package")
    find_package(minkindr REQUIRED)
    message(STATUS "Using system minkindr")
  endif()

  ############
  # PROTOBUF #
  ############
  set(PROTO_DEFNS proto/voxblox/Block.proto
                  proto/voxblox/Layer.proto)
  set(BASE_PATH "proto")

  # Generate protobuf messages
  PROTOBUF_GENERATE_CPP(PROTO_SRCS PROTO_HDRS ${PROTO_DEFNS})

endif()

####################
# SET SOURCE FILES #
####################

set("${PROJECT_NAME}_SRCS"
  src/alignment/icp.cc
  src/core/block.cc
  src/core/esdf_map.cc
  src/core/tsdf_map.cc
  src/integrator/esdf_integrator.cc
  src/integrator/esdf_occ_integrator.cc
  src/integrator/integrator_utils.cc
  src/integrator/intensity_integrator.cc
  src/integrator/tsdf_integrator.cc
  src/io/mesh_ply.cc
  src/io/sdf_ply.cc
  src/mesh/marching_cubes.cc
  src/simulation/objects.cc
  src/simulation/simulation_world.cc
  src/utils/camera_model.cc
  src/utils/evaluation_utils.cc
  src/utils/layer_utils.cc
  src/utils/neighbor_tools.cc
  src/utils/protobuf_utils.cc
  src/utils/timing.cc
  src/utils/voxel_utils.cc
)

# ============================================================================
# Build Library Target
# ============================================================================

if(catkin_simple_FOUND)
  # ROS/Catkin build
  cs_add_library(${PROJECT_NAME}_proto ${PROTO_SRCS})
  cs_add_library(${PROJECT_NAME} ${${PROJECT_NAME}_SRCS})
  target_link_libraries(${PROJECT_NAME} ${PROJECT_NAME}_proto)

else()
  # Standalone build

  # Create protobuf library
  add_library(${PROJECT_NAME}_proto STATIC ${PROTO_SRCS} ${PROTO_HDRS})
  target_include_directories(${PROJECT_NAME}_proto PUBLIC
    ${CMAKE_CURRENT_BINARY_DIR}  # For generated headers
    ${Protobuf_INCLUDE_DIR}
  )
  target_link_libraries(${PROJECT_NAME}_proto ${Protobuf_LIBRARIES})

  # Create main library
  add_library(${PROJECT_NAME} STATIC ${${PROJECT_NAME}_SRCS})

  target_include_directories(${PROJECT_NAME} PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>  # For proto headers
    $<INSTALL_INTERFACE:include>
    ${EIGEN3_INCLUDE_DIR}
    ${GLOG_INCLUDE_DIRS}
    ${MINKINDR_INCLUDE_DIRS}
    ${Protobuf_INCLUDE_DIR}
  )

  target_link_libraries(${PROJECT_NAME} PUBLIC
    ${PROJECT_NAME}_proto
    ${GLOG_LIBRARIES}
  )

  # Windows-specific: Link Abseil if needed by glog
  if(WIN32 AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../3rdparty/lib/abseil_dll.lib")
    target_link_libraries(${PROJECT_NAME} PUBLIC
      "${CMAKE_CURRENT_SOURCE_DIR}/../../3rdparty/lib/abseil_dll.lib"
    )
  endif()

endif()

############
# BINARIES #
############

# Only build test binaries in catkin mode
if(catkin_simple_FOUND)
  add_executable(tsdf_to_esdf
    test/tsdf_to_esdf.cc
  )
  target_link_libraries(tsdf_to_esdf ${PROJECT_NAME})

  add_executable(test_load_esdf
    test/test_load_esdf.cc
  )
  target_link_libraries(test_load_esdf ${PROJECT_NAME})
endif()

#########
# TESTS #
#########

# Only build tests in catkin mode
if(catkin_simple_FOUND)
  add_custom_target(test_data)
  add_custom_command(TARGET test_data
                    COMMAND rm -rf test_data
                    COMMAND mkdir -p test_data
                    COMMAND cp -r ${CMAKE_SOURCE_DIR}/test/test_data/*
                                  test_data/ || :)

  #add_definitions(-DVISUALIZE_UNIT_TEST_RESULTS)

  catkin_add_gtest(test_approx_hash_array
    test/test_approx_hash_array.cc
  )
  target_link_libraries(test_approx_hash_array ${PROJECT_NAME})

  catkin_add_gtest(test_tsdf_map
    test/test_tsdf_map.cc
  )
  target_link_libraries(test_tsdf_map ${PROJECT_NAME})

  catkin_add_gtest(test_protobuf
    test/test_protobuf.cc
  )
  target_link_libraries(test_protobuf ${PROJECT_NAME})

  catkin_add_gtest(test_tsdf_interpolator
    test/test_tsdf_interpolator.cc
  )
  target_link_libraries(test_tsdf_interpolator ${PROJECT_NAME})

  catkin_add_gtest(test_layer
    test/test_layer.cc
  )
  target_link_libraries(test_layer ${PROJECT_NAME})

  catkin_add_gtest(test_merge_integration
    test/test_merge_integration.cc
  )
  target_link_libraries(test_merge_integration ${PROJECT_NAME})

  catkin_add_gtest(test_layer_utils
    test/test_layer_utils.cc
  )
  target_link_libraries(test_layer_utils ${PROJECT_NAME})

  catkin_add_gtest(test_sdf_integrators
    test/test_sdf_integrators.cc
  )
  target_link_libraries(test_sdf_integrators ${PROJECT_NAME})

  catkin_add_gtest(test_bucket_queue
    test/test_bucket_queue.cc
  )
  target_link_libraries(test_bucket_queue ${PROJECT_NAME})

  catkin_add_gtest(test_clear_spheres
    test/test_clear_spheres.cc
  )
  target_link_libraries(test_clear_spheres ${PROJECT_NAME})

endif()

##########
# EXPORT #
##########

if(catkin_simple_FOUND)
  # ROS/Catkin export
  cs_install()
  cs_export(INCLUDE_DIRS ${CATKIN_DEVEL_PREFIX}/include)

else()
  # Standalone installation
  install(TARGETS ${PROJECT_NAME} ${PROJECT_NAME}_proto
    EXPORT voxbloxTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
  )

  install(DIRECTORY include/
    DESTINATION include
  )

  install(FILES ${PROTO_HDRS}
    DESTINATION include/voxblox/proto
  )

  install(EXPORT voxbloxTargets
    FILE voxbloxTargets.cmake
    NAMESPACE voxblox::
    DESTINATION lib/cmake/voxblox
  )

endif()
