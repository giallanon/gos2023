//////////////////// push constant
layout(push_constant) uniform PushConstantData
{
    uvec2   texture_wh;
	uint	texture_index;
} pc;

//////////////////// descr-set 1
layout(set = 1, binding = 0) uniform UBO_1_0
{
    uvec2    screen_wh;
} scene;

//////////////////// descr-set 2
//elenco dei quad  da renderizzare
struct QuadInfo
{
	//uvec2
	int packed_quad_x_y;
	int packed_quad_w_h;
	int packed_texture_u0_v0;	//coordinate della texture da applicare
	int packed_texture_u1_v1;
	uint color_ARGB;
};

layout(set = 2, binding = 0) readonly buffer SBO_2_0
{
	QuadInfo	data[];
} quadList;


