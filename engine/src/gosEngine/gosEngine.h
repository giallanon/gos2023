#ifndef _gosEngine_h_
#define _gosEngine_h_
#include "gosEngineEnumAndDefine.h"
#include "gosEngine_vtxBufferMan.h"
#include "gosEngine_idxBufferMan.h"
#include "gosEngine_scene.h"
#include "renderPipe/gosEngineRenderPipe.h"
#include "../gos/logger/gosLoggerStdout.h"
#include "../gos/gosObjectPool.h"
#include "../gosAsset2/gosAsset2.h"
#include "../gos/memory/gosAllocatorHeap.h"
#include "res2/loaders/Loader.h"


typedef gos::engine::RenderPipe::Renderer	ERenderer;

namespace gos
{
	namespace gui
	{
		class Renderer;	//fwd
	};

	/****************
	 * @brief   Engine
	 * 
	 */
	class Engine
	{
	public:
		struct InitParam
		{
		public:
						InitParam()								{ set_default(); }
						InitParam(u32 width, u32 height)		{ set_default(); set_width(width); set_height(height); }

			InitParam&	set_default();
			InitParam&	set_width (u32 w)						{ mainWin_w=w; return *this; }
			InitParam&	set_height(u32 h)						{ mainWin_h=h; return *this; }
			InitParam&	set_font_size(u8 u)						{ default_font_size=u; return *this; }

		private:
			void		priv_find_commonAsset_folder() const;

		private:
			u32 mainWin_w;
			u32 mainWin_h;
			u8	default_font_size;

		friend Engine;
		};

		struct InputEvent
		{
			u32 actionID;
			i16 value;
		};

	public:
		gos::GPU                	*gpu;
		gos::input::ContextStack	*input_ctx_stack;
		gos::input::Context     	*input_ctx_global;

	public:
							Engine();
							~Engine()                                   { unsetup(); }

		bool                setup (const InitParam &init_param);
		void                unsetup();

		bool                asset_rebuildAll();
		bool                asset_build();
		void 				asset_hotreload (asset2::UID assetUID);

		/* update:  ritorna false se la mainwin e' stata chiusa */
		bool				update();
		u64					get_frame_num() const 						{ return frame_num; }

		/* @brief	inputEvent_getNext
		 *			Ritorna true fintanto che ci sono <InputEvent> in coda
		 *			Dopo aver chiamato inputEvent_getNext(), sono valide anche inputEvent_getMouseStatus(), inputEvent_getBtnModifier()
		 *			e inputEvent_getBtnStatus().
		 *			inputEvent_getBtnStatus() ci dice se l'actionID e' stata premuta o rilasciata (nel caso ci sia di mezzo un bottone).
		 *			inputEvent_getBtnModifier() invece riporta lo stato attuale dei bottoni speciali (ALT, CTRL) indipendentemente dal fatto
		 *			che actionID si riferisca ad un bottone o ad un asse
		 */		
		bool                            inputEvent_getNext (InputEvent *out);
		void							inputEvent_go_back_one_event();
		const input::MouseStatus*       inputEvent_getMouseStatus() const;
		const input::sButtonModifier*   inputEvent_getBtnModifier() const;
		input::eButtonStatus			inputEvent_getBtnStatus() const;

		/* @brief	mouse_mode
		 *			Se mouse mode == ABSOLUTE, allora il cursore di default viene mostrato e gli eventi di input relativi agli assi x,y
		 *			del mouse sono considerati assoluti (e muovono il puntatore del mouse).
		 *			Se mouse mode == RELATIVE, il cursore e' nascosto, gli input sono relativi e il puntatore non viene mosso */		 
		input::eMouseMode   mouse_get_mode() const;
		void			    mouse_set_mode (input::eMouseMode mode);


		/* @brief	GUI_input...
		 *			Se abilitato, viene automaticamente attivato l'input_ctx relativo alla GUI*/
		void 		GUI_input_toggle();
		void 		GUI_input_enable(bool b=true);
		void 		GUI_input_disable()												{ GUI_input_enable(false); }
		bool 		GUI_input_is_enabled() const;

		//============================= rendering
					template<class ERENDERER>
		ERENDERER* 	renderer_add ()													{ return renderPipe.renderer_add<ERENDERER>(); }
		void 		renderer_remove (ERenderer *r)									{ renderPipe.renderer_remove(r); }
		void		render (gos::gpu::SwapchainImg swapchainImg, GPUCmdBufferHandle cmdBufferHandl, gos::geom::Camera3 *cam);


		//=============================
		void            toggleFullscreen()                              			{ gpu->toggleFullscreen(); }
		void            toggleVSync();


		//============================= vtxBuffer
		bool            vtxBuffer_create (u32 sizeInByte, eMemAccessMode mode, VtxBufferH *out_handle);
		void            release (VtxBufferH &handle)																		{ res2__release(handle); }
		bool            get (VtxBufferH handle, const VtxBufferData **out)													{ return res2__get_or_schedule_loadT<res2::VtxBuffer>(handle, out, 0); }

		//============================= idxBuffer
		bool            idxBuffer_create (u32 sizeInByte, eMemAccessMode mode, IdxBufferH *out_handle);
		void            release (IdxBufferH handle)																			{ res2__release(handle); }
		bool            get (IdxBufferH handle, const IdxBufferData **out)													{ return res2__get_or_schedule_loadT<res2::IdxBuffer>(handle, out, 0); }

		//============================= texture2D
		bool            texture2D_createFromAsset (const char *runtimeName, TextureH *out_handle, res2::eLoadMode loadMode = res2::eLoadMode::onDemand);
		bool            texture2D_create (u16 dimx, u16 dimy, u8 nMipMap, eImageFormat fmt, eMemAccessMode memAccessMode, const void *srcDATA, TextureH *out_handle, const TexChannelSwizzle &swizzle = TexChannelSwizzle());
		bool            texture2D_create (const gos::Image *im, u8 srcTextureNum, eMemAccessMode memAccessMode, TextureH *out_handle, const TexChannelSwizzle &swizzle = TexChannelSwizzle());
		void            release (TextureH &handle)																			{ res2__release(handle); }
		bool            get (TextureH handle, const TextureData **out, u32 timeout_msec = 0)								{ return res2__get_or_schedule_loadT<res2::Texture2d>(handle, out, timeout_msec); }
		bool 			texture2D_update_mipmap (TextureH &handle, const void *srcDATA, u8 mip_map=0);
		
		bool            get_texture_bianca (const TextureData **out)														{ return get(handle_texture_bianca, out, 0); }
		TextureH		get_handle_texture_bianca()																			{ return handle_texture_bianca; }

		//============================= vtxshader
		bool            vtxshader_createFromAsset (const char *runtimeName, VtxShaderH *out_handle, res2::eLoadMode loadMode = res2::eLoadMode::onDemand);
		bool            vtxshader_createFromFile (const char *filename, const char *mainFnName, VtxShaderH *out_handle);
		bool            vtxshader_createFromMemory (const void *bufferIN, u32 bufferSize, const char *mainFnName, VtxShaderH *out_handle);
		void            release (VtxShaderH &handle)																			{ res2__release(handle); }
		bool            get (VtxShaderH handle, const VtxShaderData **out, u32 timeout_msec = 0)								{ return res2__get_or_schedule_loadT<res2::VtxShader>(handle, out, timeout_msec); }

		//============================= pxlshader
		bool            pxlshader_createFromAsset (const char *runtimeName, PxlShaderH *out_handle, res2::eLoadMode loadMode = res2::eLoadMode::onDemand);
		bool            pxlshader_createFromFile (const char *filename, const char *mainFnName, PxlShaderH *out_handle);
		bool            pxlshader_createFromMemory (const void *bufferIN, u32 bufferSize, const char *mainFnName, PxlShaderH *out_handle);
		void            release (PxlShaderH &handle)																			{ res2__release(handle); }
		bool            get (PxlShaderH handle, const PxlShaderData **out, u32 timeout_msec = 0)								{ return res2__get_or_schedule_loadT<res2::PxlShader>(handle, out, timeout_msec); }

		//============================= pipeline
		bool            pipeline_createFromAsset (const char *runtimeName, PipelineH *out_handle, res2::eLoadMode loadMode = res2::eLoadMode::onDemand);
		bool            pipeline_create (const gpu::Pipeline_def &rpd, PipelineH *out_handle);
		void            release (PipelineH &handle)																				{ res2__release(handle); }
		bool            get (PipelineH handle, const PipelineData **out, u32 timeout_msec = 0)									{ return res2__get_or_schedule_loadT<res2::Pipeline>(handle, out, timeout_msec); }

		/*============================= GPUShape
		 * Le GPUShape create vengono automaticamente bindate a VB e IB tramite <vtxBufferMan, idxBufferMan> utilizzando
		 * il localStageHelper
		 */
		bool            GPUShape_createFromAsset (const char *runtimeName, GPUShapeH *out_handle, res2::eLoadMode loadMode = res2::eLoadMode::onDemand);
		bool            GPUShape_create (const gos::Shape *shape, GPUShapeH *out_handle);
		void            release (GPUShapeH &handle)																				{ res2__release(handle); }
		bool            get (GPUShapeH handle, const GPUShapeData **out, u32 timeout_msec = 0)									{ return res2__get_or_schedule_loadT<res2::GPUShape>(handle, out, timeout_msec); }

		//============================= material
		bool            materialPBR_createFromAsset (const char *runtimeName, MaterialPBRH *out_handle, res2::eLoadMode loadMode = res2::eLoadMode::onDemand);
		bool            materialPBR_create (MaterialPBRH *out_handle);
		void			release (MaterialPBRH &handle)																			{ res2__release(handle); }
		bool            get (MaterialPBRH handle, const MaterialPBRData **out, u32 timeout_msec = 0)							{ return res2__get_or_schedule_loadT<res2::MaterialPBR>(handle, out, timeout_msec); }

		bool 			get_for_update (MaterialPBRH handle, MaterialPBRDataUpd *out, u32 timeout_msec = 0);
		bool 			materialPBR_update_renderer_binding (MaterialPBRDataUpd *data, u8 renderer_uid, u32 user_data);
		void            materialPBR_update_texture_diffuse (MaterialPBRDataUpd *data, TextureH tex_handle);
		void            materialPBR_update_texture_normal (MaterialPBRDataUpd *data, TextureH tex_handle);

		//============================= skeleton
		bool            skeleton_createFromAsset (const char *runtimeName, SkeletonH *out_handle, res2::eLoadMode loadMode = res2::eLoadMode::onDemand);
		bool            skeleton_createFromMemory (const u8 *buffer, u32 sizeof_buffer, SkeletonH *out_handle);
		bool            skeleton_create (const Skeleton &sk, SkeletonH *out_handle);
		void			release (SkeletonH &handle)																				{ res2__release(handle); }
		bool            get (SkeletonH handle, const SkeletonData **out, u32 timeout_msec = 0)									{ return res2__get_or_schedule_loadT<res2::Skeleton>(handle, out, timeout_msec); }

		//============================= model3d
		bool            model_createFromAsset (const char *runtimeName, ModelH *out_handle, res2::eLoadMode loadMode = res2::eLoadMode::onDemand);
		bool			model_create (SkeletonH handle_skeleton, u16 num_shape, u16 num_material, u16 num_meshes, ModelH *out_handle);
		bool			model_clone (ModelH handle_src, ModelH *out_handle, u32 timeout_msec = 0);
		void			release (ModelH &handle)																				{ res2__release(handle); }
		bool            get (ModelH handle, const ModelData **out, u32 timeout_msec = 0)										{ return res2__get_or_schedule_loadT<res2::Model3d>(handle, out, timeout_msec); }

		bool 			get_for_update (ModelH handle, ModelDataUpd *out, u32 timeout_msec = 0);
		void            model_update_material (ModelDataUpd *data, u32 material_index, MaterialPBRH material_handle, const char *name__can_be_NULL = NULL);
		void            model_update_gpushape (ModelDataUpd *data, u32 shape_index, GPUShapeH shape_handle, const char *name__can_be_NULL = NULL);
		void            model_update_skeleton (ModelDataUpd *data, SkeletonH sk_handle);
		void            model_update_mesh (ModelDataUpd *data, u32 mesh_num, u16 shape_index, u16 bone_index, u16 material_index, const char *name__can_be_NULL = NULL);

		//============================= model instance
		bool            modelinst_create (ModelH model_handle, ModelInstH *out_handle);
		void			release (ModelInstH &handle)																				{ res2__release(handle); }
		bool            get (ModelInstH handle, const ModelInstData **out, u32 timeout_msec = 0)									{ return res2__get_or_schedule_loadT<res2::ModelInstance>(handle, out, timeout_msec); }

		void 			modelinst_getWMatrix (ModelInstH handle, mat4x4f *out_matW);
		void            modelinst_applyTransform (ModelInstH handle, const mat4x4f &matW);


	private:
		void			priv_setup_input_ctx();
		bool			priv_setup_renderPipe();

		void			priv_modelinst_applyTransform_ric (const gos::Bone *model_listof_bones, gos::Bone *listof_bones, u32 boneIndex, const mat4x4f &parent_matW) const;
		bool 			priv_materialPBR_bind_texture (res2::ResDescr *res_materialPRB, asset2::UID texture_uid, TextureData **out_data);
		void 			priv__materialPBR_update_texture (MaterialPBRDataUpd *dataIN, TextureH tex_handle, res2::Texture2d::Data **target);

		void            priv_texture2D__add_to_mega_array (TextureData *data, u32 desired_index=u32MAX);
		void            priv_texture2D__remove_from_mega_array (TextureData *data);
		bool            priv_texture2D_create_ex (u16 dimx, u16 dimy, u8 nMipMap, eImageFormat fmt, eMemAccessMode memAccessMode, const void *srcDATA, TextureH *out_handle, u32 desired_texture_index, const TexChannelSwizzle &swizzle);

		void 			priv_gpushape_build (const gos::Shape *shape, GPUShapeData *data);

	private:
		gos::Allocator				*allocator;
		bool						bQuitEngine;
		u64							frame_num;		//incrementato ad ogni chiamata di update()
		input::ResolvedEvtList		evtList;
		engine::VtxBufferMan		vtxBufferMan;
		engine::IdxBufferMan		idxBufferMan;
		gpu::StageHelper			localStageHelper;

		gos::Logger					*asset_logger;
		asset2::DBContext			asset_ctx;

		TextureH					handle_texture_bianca;
		engine::RenderPipe			renderPipe;
		gui::Renderer				*gui_renderer;
		

	//============= res 2 =============
	private:
		typedef gos::FastHashMap<asset2::UID, res2::ResHandle>	Res2_Resource_vs_signatureUID_HashMap;
		typedef eRes2LoadResult (Engine::*FN_res2__on_file_loaded) (const res2::CallbackData_onLoad *data);
		typedef void (Engine::*FN_res2__on_destroy) (res2::ResDescr *descr);
		typedef void (Engine::*FN_res2__on_hot_reload) (res2::ResDescr *asset_descr, asset2::UID new_res_signatureUID);
		typedef void (Engine::*FN_res2__on_become_rdy) (res2::ResDescr *descr);

	public:
						//chiamata da res2::internal__on_children_become_ready
		void			res2__callbak_on_resource_become_rdy (res2::ResDescr *descr);

	private:		
		void            res2__vtxBufferRes_callback_on_destroy (res2::ResDescr *descr);
		void            res2__idxBufferRes_callback_on_destroy (res2::ResDescr *descr);
		eRes2LoadResult	res2__textureRes_callback_on_load (const res2::CallbackData_onLoad *callback_data);
		void            res2__textureRes_callback_on_destroy (res2::ResDescr *descr);
		void            res2__textureRes_callback_on_hot_reload (res2::ResDescr *asset_descr, asset2::UID new_signatureUID)		{ res2__callback_on_hot_reloadT<res2::Texture2d>(asset_descr, new_signatureUID); }
		eRes2LoadResult	res2__vtxShaderRes_callback_on_load (const res2::CallbackData_onLoad *callback_data);
		void            res2__vtxShaderRes_callback_on_destroy (res2::ResDescr *descr);
		void            res2__vtxShaderRes_callback_on_hot_reload (res2::ResDescr *asset_descr, asset2::UID new_signatureUID)	{ res2__callback_on_hot_reloadT<res2::VtxShader>(asset_descr, new_signatureUID); }
		eRes2LoadResult	res2__pxlShaderRes_callback_on_load (const res2::CallbackData_onLoad *callback_data);
		void            res2__pxlShaderRes_callback_on_destroy (res2::ResDescr *descr);
		void            res2__pxlShaderRes_callback_on_hot_reload (res2::ResDescr *asset_descr, asset2::UID new_signatureUID)	{ res2__callback_on_hot_reloadT<res2::PxlShader>(asset_descr, new_signatureUID); }
		eRes2LoadResult	res2__pipelineRes_callback_on_load (const res2::CallbackData_onLoad *callback_data);
		void            res2__pipelineRes_callback_on_destroy (res2::ResDescr *descr);
		void            res2__pipelineRes_callback_on_hot_reload (res2::ResDescr *asset_descr, asset2::UID new_signatureUID)	{ res2__callback_on_hot_reloadT<res2::Pipeline>(asset_descr, new_signatureUID); }
		eRes2LoadResult	res2__gpushapeRes_callback_on_load (const res2::CallbackData_onLoad *callback_data);
		void            res2__gpushapeRes_callback_on_destroy (res2::ResDescr *descr);
		void            res2__gpushapeRes_callback_on_hot_reload (res2::ResDescr *asset_descr, asset2::UID new_signatureUID)	{ res2__callback_on_hot_reloadT<res2::GPUShape>(asset_descr, new_signatureUID); }
		eRes2LoadResult	res2__materialPBR_callback_on_load (const res2::CallbackData_onLoad *callback_data);
		void            res2__materialPBR_callback_on_destroy (res2::ResDescr *descr);
		void            res2__materialPBR_callback_on_hot_reload (res2::ResDescr *asset_descr, asset2::UID new_signatureUID)	{ res2__callback_on_hot_reloadT<res2::MaterialPBR>(asset_descr, new_signatureUID); }
		eRes2LoadResult	res2__skeletonRes_callback_on_load (const res2::CallbackData_onLoad *callback_data);
		void            res2__skeletonRes_callback_on_destroy (res2::ResDescr *descr);
		void            res2__skeletonRes_callback_on_hot_reload (res2::ResDescr *asset_descr, asset2::UID new_signatureUID)	{ res2__callback_on_hot_reloadT<res2::Skeleton>(asset_descr, new_signatureUID); }
		eRes2LoadResult	res2__modelRes_callback_on_load (const res2::CallbackData_onLoad *callback_data);
		void            res2__modelRes_callback_on_destroy (res2::ResDescr *descr);
		void            res2__modelRes_callback_on_hot_reload (res2::ResDescr *asset_descr, asset2::UID new_signatureUID)		{ res2__callback_on_hot_reloadT<res2::Model3d>(asset_descr, new_signatureUID); }
		void            res2__modelInst_callback_on_destroy (res2::ResDescr *descr);
		void            res2__modelInst_callback_on_become_rdy (res2::ResDescr *descr);

		void 			res2__flushLoaderThreadMsg();
		void 			res2__register_resource (res2::eResType type, FN_res2__on_file_loaded on_file_loaded, FN_res2__on_destroy on_destroy, FN_res2__on_hot_reload on_hot_reload, FN_res2__on_become_rdy on_become_rdy);
		eRes2LoadResult	res2__callbak_on_file_loaded (res2::CallbackData_onLoad *data);
		void 			res2__callbak_on_destroy (res2::ResDescr *descr);
		void 			res2__callbak_on_hot_reload (res2::ResDescr *asset_descr, asset2::UID new_res_signatureUID);
		bool 			res2__get_or_schedule_load (res2::ResDescr *descr, u32 timeout_msec);
		void 			res2__release (res2::ResHandle handle);
		res2::ResDescr*	res2__get_descriptor (res2::ResHandle handle)	{ return res2MemManager.get(handle); }

						template<typename RES2_TYPE, typename ASSET = typename RES2_TYPE::Asset>
		ASSET*			res2__get_or_create_asset_from_rtname (const char *debug_called_from, const char *rtname, res2::eLoadMode loadMode)
						{
							asset2::UID signatureUID;
							asset2::UID assetUID;
							if (!asset2::asset_rtname_exists (asset_ctx, rtname, &assetUID, NULL, &signatureUID))
							{
								logger::err ("%s(%s) => invalid runtime name\n", debug_called_from, rtname);
								return NULL;
							}

							return res2__get_or_create_asset_from_UIDs<RES2_TYPE>(debug_called_from, assetUID, signatureUID, loadMode);
						}
						
						template<typename RES2_TYPE, typename ASSET = typename RES2_TYPE::Asset>
		ASSET*			res2__get_or_create_asset_from_assetUID (const char *debug_called_from, asset2::UID assetUID, res2::eLoadMode loadMode)
						{
							assert (assetUID.isAnAsset());
							asset2::UID signatureUID;
							if (!asset2::asset_get_info (asset_ctx, assetUID, NULL, &signatureUID))
							{
								logger::err ("%s => assetUID does not match with a signatureUID\n", debug_called_from);
								return NULL;
							}
							return res2__get_or_create_asset_from_UIDs<RES2_TYPE>(debug_called_from, assetUID, signatureUID, loadMode);
						}

						template<typename RES2_TYPE, typename ASSET = typename RES2_TYPE::Asset, typename RESOURCE = typename RES2_TYPE::Resource>
		ASSET*			res2__get_or_create_asset_from_UIDs (const char *debug_called_from, asset2::UID assetUID, asset2::UID signatureUID, res2::eLoadMode loadMode)
						{
							//using RESOURCE = typename RES2_TYPE::Resource;
							//using ASSET = typename RES2_TYPE::Asset;

							assert (assetUID.isAnAsset());
							assert (signatureUID.isASignature());

							//se l'assetUID esiste gia', lo ritorno
							res2::ResHandle hh;
							if (res2_known_assetUID_HashMap.find(assetUID, &hh))
							{
								res2::ResDescr *descr = res2__get_descriptor(hh);
								res2::inc_refCount (descr);
								return reinterpret_cast<ASSET*>( descr );
							}

							//altrimenti lo creo
							ASSET *asset = res2MemManager.reserveT<ASSET> (&hh);
							if (NULL == asset)
							{
								logger::err ("%s => can't create handle\n", debug_called_from);
								return NULL;
							}
							asset->base.UID = assetUID;
								
							//asset e' ready di default visto che dipendde unicamente dai suoi figli
							res2::change_state (&asset->base, res2::eStatus::ready, "created");
							res2_known_assetUID_HashMap.insert_if_not_exists (assetUID, hh);	

							asset_logger->inc_indent();
							{
								//questo asset ha come figlio la risorsa <signatureUID>
								RESOURCE *child_res = res2__get_or_create_from_signatureUID<RES2_TYPE> (signatureUID);
								assert (NULL != child_res);
								res2::add_child (&asset->base, &child_res->base);

								//punto il campo asset->res_data_pt alla risorsa->data
								asset->res_data_pt = &child_res->data;

							}
							asset_logger->dec_indent();

							//se richiesto, schedulo il load
							if (res2::eLoadMode::asap == loadMode)
								res2__get_or_schedule_load (&asset->base, 0);

							return asset;
						}
						
						template<class RES2_TYPE>
		res2::ResDescr*	res2__find_child_with_type_and_data (const res2::ResDescr *descr, const void *data_ptr)
						{
							using RESOURCE = typename RES2_TYPE::Resource;
							using ASSET = typename RES2_TYPE::Asset;

							res2::ResHandleChain *p = descr->list_figli;
							while (p)
							{
								if (RES2_TYPE::get_type() == p->descr->get_type())
								{
									if (p->descr->isAnAsset())
									{
										ASSET *asset = reinterpret_cast<ASSET*> ( p->descr );
										if (data_ptr == asset->res_data_pt)
											return &asset->base;
									}
									else
									{
										RESOURCE *res = reinterpret_cast<RESOURCE*> (p->descr);
										if (data_ptr == &res->data)
											return &res->base;
									}
								}
								p = p->next;
							}
							return NULL;
						}

						template<class RES2_TYPE, class DATA=decltype(RES2_TYPE::Data)>
		bool 			res2__get_or_schedule_loadT (res2::ResHandle handle, DATA **out, u32 timeout_msec)
						{
							using RESOURCE = typename RES2_TYPE::Resource;
							using ASSET = typename RES2_TYPE::Asset;

							//dall'handle recupero il descrittore
							res2::ResDescr *descr = res2MemManager.get (handle);
							if (NULL == descr)
								return false;

							if (!res2__get_or_schedule_load (descr, timeout_msec))
								return false;

							//dal descrittore deduco se stiamo puntando ad una risorsa o un asset
							if (descr->UID.isAnAsset())
							{
								ASSET *asset = reinterpret_cast<ASSET*> (descr);
								*out = asset->res_data_pt;
							}
							else
							{
								RESOURCE *res = reinterpret_cast<RESOURCE*> (descr);
								*out = &res->data;
							}
							return true;
						}

						template<typename RES2_TYPE, typename RESOURCE = typename RES2_TYPE::Resource>
		RESOURCE*		res2__get_or_create_from_signatureUID (asset2::UID signatureUID)
						{
							//using RESOURCE = typename RES2_TYPE::Resource;
							assert (signatureUID.is_valid() && signatureUID.isASignature());

							//se la signatureUID esiste gia'...
							res2::ResHandle hh;
							if (res2_known_signatureUID_HashMap.find(signatureUID, &hh))
							{
								res2::ResDescr *descr = res2__get_descriptor(hh);
								res2::inc_refCount (descr);
								return reinterpret_cast<RESOURCE*>( descr );
							}

							//altrimenti la creo
							RESOURCE *res = res2MemManager.reserveT<RESOURCE> (&hh);
							if (NULL == res)
							{
								logger::err ("Engine::res2__get_or_create_from_signatureUID() => can't create handle\n");
								return NULL;
							}
							
							res->base.UID = signatureUID;
							res2::change_state (&res->base, res2::eStatus::unloaded, "created");
							res2_known_signatureUID_HashMap.insert_if_not_exists (signatureUID, hh);
							return res;
						}		
	
						template<typename RES2_TYPE>
		void 			res2__callback_on_hot_reloadT (res2::ResDescr *asset_descr, asset2::UID new_signatureUID)
						{
							using RESOURCE = typename RES2_TYPE::Resource;
							using ASSET = typename RES2_TYPE::Asset;

							//questa viene chiamata solo sugli asset
							assert (asset_descr->UID.is_valid() && asset_descr->UID.isAnAsset());
							assert (new_signatureUID.is_valid() && new_signatureUID.isASignature());

							RESOURCE *new_child_res = res2__get_or_create_from_signatureUID<RESOURCE> (new_signatureUID);
							assert (NULL != new_child_res);
							res2::add_child (asset_descr, &new_child_res->base);

							//punto il campo asset->res_data_pt alla risorsa->data
							ASSET *asset = reinterpret_cast<ASSET*>( asset_descr );
							asset->res_data_pt = &new_child_res->data;
						}

	private:
		res2::MemManager		res2MemManager;
		Res2_Resource_vs_signatureUID_HashMap	res2_known_signatureUID_HashMap;
		Res2_Resource_vs_signatureUID_HashMap	res2_known_assetUID_HashMap;
		FN_res2__on_file_loaded	res2FNList_onFileLoaded[(u8)res2::eResType::NUM_MAX];
		FN_res2__on_destroy		res2FNList_onDestroy[(u8)res2::eResType::NUM_MAX];
		FN_res2__on_hot_reload	res2FNList_onHotReload[(u8)res2::eResType::NUM_MAX];
		FN_res2__on_become_rdy	res2FNList_onBecomeRdy[(u8)res2::eResType::NUM_MAX];

		//================= res2  loader thread stuff ============
	private:		
		static i16	        res2__LoaderThread_mainFN (void *params);
		GOSThreadHandle 	res2__hThreadLoader;
		HThreadMsgR     	res2__msgq_1R;
		HThreadMsgW     	res2__msgq_1W;
		HThreadMsgR     	res2__msgq_2R;
		HThreadMsgW     	res2__msgq_2W;           


	}; //class Engine
} //namespace gos


#endif //_gosEngine_h_

