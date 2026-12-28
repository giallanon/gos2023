#include "gosGUIRenderer.h"
#include "../gosEngine/gosEngine.h"
#include "../gosShape/gosShapeVtxArrayWriter.h"

using namespace gos;
using namespace gos::gui;


//********************************
Renderer::Renderer()
{
	eng = NULL;
	gpu = NULL;
	num_instance_to_render = 0;
	memset(&current_scene_data, 0, sizeof(current_scene_data));
}

//********************************
void Renderer::on__detach (const gos::engine::RenderPipe::Context &ctx)
{
	eng->release(handle_shape_quad);
	eng->release(handle_pipeline);
	gpu->deleteResource(handle_descrPool);
	gpu->deleteResource(ubo_scene.handle_ubo);
	gpu->deleteResource(sbo_quadList.handle_sbo);
	gpu->deleteResource(handle_descrSet1);
	gpu->deleteResource(handle_descrSet2);
}

//********************************
bool Renderer::on__attach (const gos::engine::RenderPipe::Context &ctx, u8 renderer_UID)
{
	this->eng = ctx.engine;
	this->gpu = ctx.engine->gpu;
	this->handle_descrPool = ctx.handle_descrPool;

	//load pipe
	if (!ctx.engine->pipeline_createFromAsset ("gui_pipe", &handle_pipeline, res2::eLoadMode::asap))
	{
		logger::err ("gui::Renderer::on__attach() => can't load pipeline\n");
        return false; 
	}


	//creo la shape del singolo quad
    gos::Shape shape;
    {
        gos::VtxLayout vtxLayout;
        {
            shape::VtxLayoutWriter vtxLayoutW;

            vtxLayoutW.setup (&vtxLayout);
            vtxLayoutW.begin()
                .addPos2 (0)
                .end();
        }

        shape.reset();
        if (!shape::shapeAlloc (gos::getScrapAllocator(), vtxLayout, 4, 6, &shape))
            return false;

        gos::shape::VtxArrayWriter writer;
        writer.setup (&shape);

		gos::shape::VtxArrayWriter::Elem<vec2f> vtx;
        writer.getPos2 (&vtx);
        vtx().set(0, 0);    vtx.next();
        vtx().set(1, 0);    vtx.next();
        vtx().set(1, 1);	vtx.next();
        vtx().set(0, 1);	vtx.next();


        writer.addTris (0, 1, 2);
        writer.addTris (2, 3, 0);


		gpu::StageHelper stageHelper;
		stageHelper.setup (gpu, 1024);
		eng->GPUShape_create (&shape, stageHelper, &handle_shape_quad);
		shape::shapeFree (gos::getScrapAllocator(), &shape);
    }



    //creo un descriptor pool
    gpu->descrPool_createNew (&handle_descrPool)
        .setMaxNumDescriptorSet(3)
        .addPool_uniformBuffer(1)
        .addPool_storageBuffer(1)
        .end();
    if (handle_descrPool.isInvalid())
    {
        gos::logger::err ("gui::Renderer::on__attach() => can't create descriptor pool\n");
        return false;
    } 


    //creo gli oggetti che poi dovro' bindare ai descrittori
	//UBO "scene"
	gpu->uniformBuffer_create (sizeof(UBO_1_0_scene::Elem), eMemAccessMode::shared_cpuW, &ubo_scene.handle_ubo);

	
	///SBO con i quad da renderizzare
	{
		const u32 size = NUM_MAX_QUAD * sizeof(SBO_2_0_quadList::PackedElem);
		gpu->storageBuffer_create (size, eMemAccessMode::shared_cpuW, &sbo_quadList.handle_sbo);
	}

	//mi serve che la pipe sia loaded
    const gos::PipelineData *res_pipeline;
    GOS_DEBUG_ASSERT( eng->get (handle_pipeline, &res_pipeline, 5000) );
    {
		//creo i descriptor set
		gos::gpu::DescrSetInstanceWriter dsw;
		
        //descriptor set 1
        if (!gpu->descrSetInstance_create (handle_descrPool, res_pipeline->pipe_handle, 1, &handle_descrSet1))
        {
            gos::logger::err ("gui::Renderer::on__attach() => can't create an instance of descriptorSet_0\n");
            return false;
        }
        else
        {
            dsw.begin (gpu, handle_descrSet1)
                .bindUniformBuffer (0, ubo_scene.handle_ubo, 0)
                .end();
        }  
		
		
		//descriptor set 2        
		if (!gpu->descrSetInstance_create (handle_descrPool, res_pipeline->pipe_handle, 2, &handle_descrSet2))
		{
			gos::logger::err ("gui::Renderer::on__attach() => can't create an instance of descriptorSet_2\n");
			return false;
		}
        else
        {
            dsw.begin (gpu, handle_descrSet2)
                .bindStorageBuffer (0, sbo_quadList.handle_sbo, 0)
                .end();
        } 		
	}	
	return true;
}



//********************************
void Renderer::begin(TextureH handle_texture_atlasIN)
{
	num_instance_to_render = 0;
	cur_texture.handle.set_invalid();
	handle_texture_atlas = handle_texture_atlasIN;
	set_texture(handle_texture_atlas);
	
	gpu->begin_write (sbo_quadList.handle_sbo, &sbo_quadList.mapped);
}

//********************************
void Renderer::set_texture (TextureH handle)
{
	if (cur_texture.handle == handle)
		return;

	const TextureData *res_texture;
	if (!eng->get(handle, &res_texture))
	{
		handle = eng->get_handle_texture_bianca();
		eng->get_texture_bianca(&res_texture);
	}

	const gpu::Texture *tex_info = eng->gpu->get_info(res_texture->texHandle);
	cur_texture.handle = handle;
	cur_texture.texture_w = (u16)tex_info->dimx;
	cur_texture.texture_h = (u16)tex_info->dimy;
}

//********************************
void Renderer::add_quad (const gos::Rect2 &rect, i16 tu0, i16 tv0, i16 tu1, i16 tv1, const ColorU32 &col)
{
	SBO_2_0_quadList::PackedElem elem;
	elem.set_quad (rect.x, rect.y, (u16)rect.dimx, (u16)rect.dimy);
	elem.set_texture_u0_v0((u16)tu0, (u16)tv0);
	elem.set_texture_u1_v1((u16)tu1, (u16)tv1);
	elem.color_ARGB = col.argb;

	const u32 offset = sizeof(elem) * num_instance_to_render;
	num_instance_to_render++;
	sbo_quadList.mapped.write (&elem, sizeof(elem), offset);	
}

//********************************
void Renderer::add_quad (const gos::Rect2 &rect, const Rect2 &rect_texture, const ColorU32 &col)
{
	add_quad (rect, rect_texture.x, rect_texture.y, rect_texture.x + rect_texture.dimx-1, rect_texture.y + rect_texture.dimy-1, col);
}

//********************************
void Renderer::add_char (const gui::RChar &c, const ColorU32 &col)
{
	SBO_2_0_quadList::PackedElem elem;
	elem.set_quad (c.x, c.y, c.dimx, c.dimy);
	elem.set_texture_u0_v0(c.tu, c.tv);
	elem.set_texture_u1_v1(c.tu + c.dimx, c.tv + c.dimy);
	elem.color_ARGB = col.argb;

	const u32 offset = sizeof(elem) * num_instance_to_render;
	num_instance_to_render++;
	sbo_quadList.mapped.write (&elem, sizeof(elem), offset);
}

//********************************
void Renderer::end()
{
	sbo_quadList.mapped.end();
}

//********************************
void Renderer::on__render (const gos::engine::RenderPipe::Context &ctx, gos::gpu::RenderCtx &rctx)
{
	if (0 == num_instance_to_render)
		return;

	const gos::PipelineData *res_pipeline;
    if (!eng->get (handle_pipeline, &res_pipeline))
    {
        return;
    }

	const GPUShapeData *res_shape_segmento;
    if (!eng->get (handle_shape_quad, &res_shape_segmento))
	{
		return;  
	}

	const TextureData *cur_texture_data;
	if (!eng->get(cur_texture.handle, &cur_texture_data))
	{
		return;
	}


	//UBO scene
	{
		UBO_1_0_scene::Elem elem;
		elem.screen_w = eng->gpu->swapChain_getWidth();
		elem.screen_h = eng->gpu->swapChain_getHeight();

		if (memcmp(&current_scene_data, &elem, sizeof(elem)) != 0)
		{
			current_scene_data = elem;
			gpu->begin_write (ubo_scene.handle_ubo, &ubo_scene.mapped);
			ubo_scene.mapped.write(&elem, sizeof(elem), 0);
			ubo_scene.mapped.end();
		}
	}
		
	//push data
	const vec2u	texture_wh(cur_texture.texture_w, cur_texture.texture_h);

	//command
    rctx.bindPipeline (res_pipeline->pipe_handle)
        .bindDescriptorSet (ctx.handle_descrSet0, 0)
        .bindDescriptorSet (handle_descrSet1, 1)
		.bindDescriptorSet (handle_descrSet2, 2)
		.pushConstant(0, texture_wh.values, sizeof(texture_wh))
        .pushConstant(1, &cur_texture_data->index, sizeof(u32))
		.bindVtxIdxBuffer (res_shape_segmento->vbHandle, 0, res_shape_segmento->ibHandle, 0);

	rctx.drawIndexed (6, num_instance_to_render, 0, 0, 0);
}



