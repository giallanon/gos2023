//////////////////// push constant
layout(push_constant) uniform PushConstantData
{
	uint	texture_index;
    uint    texture_w;
    uint    texture_h;
} pc;

//////////////////// descr-set 1
layout(set = 1, binding = 0) uniform UBO_1_0
{
    uint    screen_w;
    uint    screen_h;
} scene;

//////////////////// descr-set 2
//elenco dei quad  da renderizzare
struct QuadInfo
{
	//uvec2
	int quad_x;
	int quad_y;
	uint quad_w;
	uint quad_h;
	uint texture_x;	//coordinate della texture da applicare
	uint texture_y;
	uint texture_w;
	uint texture_h;
	uint color_ARGB;
};

layout(set = 2, binding = 0) readonly buffer SBO_2_0
{
	QuadInfo	data[];
} quadList;


