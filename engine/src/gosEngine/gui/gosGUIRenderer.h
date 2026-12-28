#ifndef _gosGUIRenderer_h_
#define _gosGUIRenderer_h_
#include "gosGUIEnumAndDefine.h"
#include "../renderPipe/gosEngineRenderPipe.h"
#include "../../gos/dataTypes/gosColorU32.h"

namespace gos
{
	namespace gui
	{
		/****************************************
		 * @brief	gui::Renderer
		 * 
		 */
		class Renderer : public engine::RenderPipe::Renderer
		{
		public:
					Renderer();
					~Renderer()																		{ }

			bool 	on__attach (const gos::engine::RenderPipe::Context &ctx, u8 renderer_UID);
			void 	on__detach (const gos::engine::RenderPipe::Context &ctx);
			void 	on__render (const gos::engine::RenderPipe::Context &ctx, gos::gpu::RenderCtx &rctx);

			void	begin(TextureH	handle_texture_atlas);
			void 	set_default_texture()												{ set_texture(handle_texture_atlas); }
			void 	set_texture (TextureH handle);
			
			void 	add_quad (const gos::Rect2 &rect, i16 tu0, i16 tv0, i16 tu1, i16 tv1, const ColorU32 &col);
			void 	add_quad (const gos::Rect2 &rect, const Rect2 &rect_texture, const ColorU32 &col);
			void 	add_char (const gui::RChar &c, const ColorU32 &col);
			void 	end();


		private:
			static constexpr u32 NUM_MAX_QUAD = 100000;

		private:
			struct PushConstData
			{
				u32	texture_index;
    			u32 texture_w;
    			u32 texture_h;
			};

			struct UBO_1_0_scene
			{
				struct Elem
				{
					u32	screen_w;
					u32 screen_h;
				};
				
				GPUUniformBufferHandle	handle_ubo;
				gos::gpu::MappedBufW	mapped;				
			};

			struct SBO_2_0_quadList
			{
				struct PackedElem
				{
					u32	quad_x_y;		//16bit per x, 16 per y
					u32 quad_w_h;		//16bit per w, 16 per h
					u32	texture_u0_v0;	//16bit per x, 16 per y
					u32	texture_u1_v1;	//16bit per x, 16 per y
					u32 color_ARGB;

					void	set_quad (i16 x, i16 y, u16 w, u16 h)			{ quad_x_y = x; quad_x_y<<=16; quad_x_y |= y; quad_w_h = w; quad_w_h<<=16; quad_w_h |= h; }
					void	set_texture_u0_v0 (u16 u, u16 v)				{ texture_u0_v0 = u; texture_u0_v0<<=16; texture_u0_v0 |= v; }
					void	set_texture_u1_v1 (u16 u, u16 v)				{ texture_u1_v1 = u; texture_u1_v1<<=16; texture_u1_v1 |= v; }
				};

				GPUStorageBufferHandle	handle_sbo;
				gos::gpu::MappedBufW	mapped;
			};
			
			struct Texture
			{
				TextureH handle;
				u32 texture_w;
				u32 texture_h;
			};

		private:
			gos::Engine					*eng;
			gos::GPU					*gpu;
			TextureH					handle_texture_atlas;
			gos::PipelineH 				handle_pipeline;
			GPUDescrPoolHandle    		handle_descrPool;
			GPUDescrSetInstanceHandle   handle_descrSet1;
			GPUDescrSetInstanceHandle   handle_descrSet2;
			GPUShapeH					handle_shape_quad;
			
			UBO_1_0_scene				ubo_scene;
			UBO_1_0_scene::Elem			current_scene_data;
			SBO_2_0_quadList			sbo_quadList;

			Texture						cur_texture;
			u32 						num_instance_to_render;

		};
	} //namespace gui
} //namespace gos


#endif //_gosGUIRenderer_h_

