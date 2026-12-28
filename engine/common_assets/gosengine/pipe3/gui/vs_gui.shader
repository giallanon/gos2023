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
	//coordinate in pixel
	const ivec2 quad_xy = ivec2(
		int( (quadList.data[gl_InstanceIndex].packed_quad_x_y >> 16) ),
		int( (quadList.data[gl_InstanceIndex].packed_quad_x_y & 0x0000FFFF) )
	);

	const ivec2 quad_wh = ivec2(
		int( (quadList.data[gl_InstanceIndex].packed_quad_w_h >> 16) ),
		int( (quadList.data[gl_InstanceIndex].packed_quad_w_h & 0x0000FFFF) )
	);

	const vec2 screen_xy = quad_xy + in_position * quad_wh;

	//texture coordinate
	const ivec2 texture_u0_v0 = ivec2(
		int( (quadList.data[gl_InstanceIndex].packed_texture_u0_v0 >> 16) ),
		int( (quadList.data[gl_InstanceIndex].packed_texture_u0_v0 & 0x0000FFFF) )
	);

	const ivec2 texture_u1_v1 = ivec2(
		int( (quadList.data[gl_InstanceIndex].packed_texture_u1_v1 >> 16) ),
		int( (quadList.data[gl_InstanceIndex].packed_texture_u1_v1 & 0x0000FFFF) )
	);

	out_texCoord = (texture_u0_v0 + in_position * (texture_u1_v1-texture_u0_v0)) / pc.texture_wh;


	//passo a coordinate NDC
	const vec2 ndc_xy = ((2.0* screen_xy) / scene.screen_wh) - 1.0;
// 	const float ndc_x = ((2.0* screen_xy.x) / scene.screen_w) - 1.0;
// 	const float ndc_y = ((2.0* screen_xy.y) / scene.screen_h) - 1.0;

	//passo al PS il vertice in clip space
	gl_Position = vec4(ndc_xy.x, ndc_xy.y, 0, 1);

	//colore
	out_diffuse_col.a = ((quadList.data[gl_InstanceIndex].color_ARGB & 0xFF000000) >> 24) / 255.0f;
	out_diffuse_col.r = ((quadList.data[gl_InstanceIndex].color_ARGB & 0x00FF0000) >> 16) / 255.0f;
	out_diffuse_col.g = ((quadList.data[gl_InstanceIndex].color_ARGB & 0x0000FF00) >> 8) / 255.0f;
	out_diffuse_col.b = ((quadList.data[gl_InstanceIndex].color_ARGB & 0x000000FF)) / 255.0f;

}
