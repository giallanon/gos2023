#version 450
#include "../PIPE3__descriptor_0.shader"
#include "descriptor_1.shader"

//input
layout(location = 0) in vec2 in_texCoord;
layout(location = 1) in vec4 in_diffuse_col;

//output
layout(location = 0) out vec4 out_colorRGBA;



void main() 
{
	const vec4 texture_col = PIPE3_sample2D_point (pc.texture_index, in_texCoord);
	
	out_colorRGBA = in_diffuse_col * texture_col;
	

}
