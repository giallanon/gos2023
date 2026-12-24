#version 450
#include "../PIPE3__descriptor_0.shader"
#include "descriptor_1.shader"


//Input
layout(location = 0) in vec2 in_position;

//output
layout(location = 0) out vec2 out_texCoord;
layout(location = 1) out vec4 out_diffuse_col;



void main() 
{
	const float screen_x = quadList.data[gl_InstanceIndex].quad_x + in_position.x * quadList.data[gl_InstanceIndex].quad_w;
	const float screen_y = quadList.data[gl_InstanceIndex].quad_y + in_position.y * quadList.data[gl_InstanceIndex].quad_h;
	const float tu = (quadList.data[gl_InstanceIndex].texture_x + in_position.x * quadList.data[gl_InstanceIndex].texture_w) / pc.texture_w;
	const float tv = (quadList.data[gl_InstanceIndex].texture_y + in_position.y * quadList.data[gl_InstanceIndex].texture_h) / pc.texture_h;


	//passo a coordinate NDC
	const float ndc_x = ((2.0* screen_x) / scene.screen_w) - 1.0;
	const float ndc_y = ((2.0* screen_y) / scene.screen_h) - 1.0;

	//passo al PS il vertice in clip space
	gl_Position = vec4(ndc_x, ndc_y, 0, 1);

	out_texCoord.x = tu;
	out_texCoord.y = tv;

	out_diffuse_col.a = ((quadList.data[gl_InstanceIndex].color_ARGB & 0xFF000000) >> 24) / 255.0f;
	out_diffuse_col.r = ((quadList.data[gl_InstanceIndex].color_ARGB & 0x00FF0000) >> 16) / 255.0f;
	out_diffuse_col.g = ((quadList.data[gl_InstanceIndex].color_ARGB & 0x0000FF00) >> 8) / 255.0f;
	out_diffuse_col.b = ((quadList.data[gl_InstanceIndex].color_ARGB & 0x000000FF)) / 255.0f;

}

