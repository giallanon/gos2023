#[[====================================================
#
#  PROJECT: gosAsset2
#
=====================================================]]
cmake_minimum_required(VERSION 4.00)

#project name and version
project(gosAsset2 VERSION 1.0.0 LANGUAGES C CXX)

#====================================================
# path di output di questo progetto
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "$<1:${PROJECT_SOURCE_DIR}/../../lib>")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "$<1:${PROJECT_SOURCE_DIR}/../../lib>")


#====================================================
# nome del file di output
composeBINARY_OUTPUT_FILENAME(${PROJECT_NAME} composedBinaryOutputFilename)
set(BINARY_OUTPUT_FILENAME ${composedBinaryOutputFilename})

#====================================================
# file da compilare
add_library(${BINARY_OUTPUT_FILENAME} STATIC
assetFile/gosAssetFile_materialPBR.cpp
assetFile/gosAssetFile_materialPBR.h
assetFile/gosAssetFile_model3D.cpp
assetFile/gosAssetFile_model3D.h

builders/gosAsset2Builder_glb_importer.cpp
builders/gosAsset2Builder_glb_importer.h
builders/gosAsset2Builder_materialPBR.cpp
builders/gosAsset2Builder_materialPBR.h
builders/gosAsset2Builder_model3d.cpp
builders/gosAsset2Builder_model3d.h
builders/gosAsset2Builder_model3d_syntax1.cpp
builders/gosAsset2Builder_model3d_syntax2.cpp
builders/gosAsset2Builder_pipe.cpp
builders/gosAsset2Builder_pipe.h
builders/gosAsset2Builder_shader.cpp
builders/gosAsset2Builder_shader.h
builders/gosAsset2Builder_tex2D.cpp
builders/gosAsset2Builder_tex2D.h
builders/gosAsset2Builder_tex2D_shaders.h
builders/gosAsset2BuilderInterface.cpp
builders/gosAsset2BuilderInterface.h

shader_reflect/spirv_reflect.c
shader_reflect/spirv_reflect.h
shader_reflect/spirv.h
shader_reflect/SPVReflect.cpp
shader_reflect/SPVReflect.h

gosAsset2.cpp
gosAsset2.h
gosAsset2Builder_report.cpp
gosAsset2Builder.cpp
gosAsset2Builder.h
gosAsset2EnumAndDefine.h
gosAsset2Monitor.cpp
gosAsset2Monitor.h
gosAsset2MonitorClient.cpp
gosAsset2MonitorClient.h
)


#====================================================
# info a video
message(" ")
message(" ")
message("GIXINFO: prj name = ${PROJECT_NAME} v${PROJECT_VERSION}")
message("         prj src dir = ${PROJECT_SOURCE_DIR}")
message("         current config = ${GOS_PLATFORM__NAME} / ${CMAKE_BUILD_TYPE}")
message("         ouput file = ${BINARY_OUTPUT_FILENAME}")
get_target_property(MAIN_CFLAGS ${BINARY_OUTPUT_FILENAME} COMPILE_OPTIONS)
message("         compiler flags: ${MAIN_CFLAGS}")


#====================================================
# additional include path
include_directories(${PROJECT_SOURCE_DIR}/../gos)
include_directories(${PROJECT_SOURCE_DIR}/../gosDB)
include_directories(${PROJECT_SOURCE_DIR}/../gosGPU)
include_directories(${PROJECT_SOURCE_DIR}/../gosImage)
include_directories(${PROJECT_SOURCE_DIR}/../gosMaterial)


#====================================================
# additional include path
# GLFW-3.38 library
set(PATH_TO_GLFW "${PROJECT_SOURCE_DIR}/../external/${GOS__GLWF_DIR}")
include_directories(${PATH_TO_GLFW}/include)

#===================================
# vulkan library
find_package(Vulkan REQUIRED)
if (NOT Vulkan_FOUND)
    message(FATAL_ERROR "Vulkan development package not found")
else()
    message("         vulkan version ${Vulkan_VERSION}")
    message("         vulkan include path ${Vulkan_INCLUDE_DIRS}")
endif()
#target_include_directories(${BINARY_OUTPUT_FILENAME} PUBLIC ${Vulkan_INCLUDE_DIRS})
#target_link_libraries(${BINARY_OUTPUT_FILENAME} "${Vulkan_LIBRARIES}")
include_directories(${Vulkan_INCLUDE_DIRS})
