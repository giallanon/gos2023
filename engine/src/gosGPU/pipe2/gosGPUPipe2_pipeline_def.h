#ifndef _gosGPUPipe2_pipeline_def_h_
#define _gosGPUPipe2_pipeline_def_h_
#include "../gosGPUEnumAndDefine.h"
#include "../vulkan/gosGPUVulkanEnumAndDefine.h"
#include "../vulkan/gosGPUVulkan.h"
#include "../../gos/gosUtils.h"
#include "../../gos/gosBit.h"

namespace gos
{
    class GPU; //fwd

    namespace gpu
    {
        struct Pipeline_def; //fwd

        /****************************************
         * @brief 
         * 
         */
        struct PushConst
        {
        public:
            void    reset()     { offset = sizeInByte = 0; shaderTypeBitmask.zero(); }

        public:
            u16                 offset;
            u16                 sizeInByte;
            eShaderTypeBitmask  shaderTypeBitmask;
        };
        
        /****************************************
         * @brief 
         * 
         */
        struct Descriptor
        {
        public:
            void    reset() { binding=0; descrType=eGPUDescriptrorType::UNKNOWN; usageBitmask.zero(); count = 0; }

        public:
            u32                         binding;
            eGPUDescriptrorType         descrType;
            eGPUDescriptrorUsageBitmask usageBitmask; 
            u32                         count;
        };

        /****************************************
         * @brief 
         * 
         */
        struct VtxLayout
        {
            u8              bindingLocation;
            eDataFormat     format;
            u8              offset;
        };


        /****************************************
         * @brief   Pipeline_def
         * 
         */
        struct Pipeline_def
        {
        public:
            static constexpr u8 ZBUFFER_FLAG__ENABLED                           = 0;
            static constexpr u8 ZBUFFER_FLAG__ZWRITE_ENABLED                    = 1;
            static constexpr u8 ZBUFFER_FLAG__ALLOW_DEPTH_TEST_ENABLE_DISABLE   = 2;
            static constexpr u8 ZBUFFER_FLAG__ALLOW_DEPTH_WRITE_ENABLE_DISABLE  = 3;

        public:
            struct sZBClearValue
            {
                f32 depth;
                f32 stencil;
            };

            struct VtxStream
            {
            public:
                VtxStream&      add (u8 bindingLocation, u8 offset, eDataFormat fmt)        { assert (numLayout < GOSGPU__NUM_MAX_VTXDECL_ATTR); list[numLayout].bindingLocation = bindingLocation; list[numLayout].offset = offset; list[numLayout].format = fmt; numLayout++; return (*this); }
                Pipeline_def&   endVtxStream()                                                 { return *def; }


                u32             calcStride() const
                {
                    u32 ret = 0;
                    for (u8 i=0; i<numLayout; i++)
                    {
                        const u32 n = list[i].offset + gos::dataformat::getSize (list[i].format);
                        if (n > ret)
                            ret = n;
                    }
                    return ret;
                }                    
                
            public:
                u8                  streamIndex;
                eVtxStreamInputRate inputRate;
                u8                  numLayout;
                VtxLayout           list[GOSGPU__NUM_MAX_VTXDECL_ATTR];

            private:
                                VtxStream()                         { def = NULL; }
                                ~VtxStream()                        { }
                void            priv_setup (Pipeline_def *defIN, u8 streamIndexIN, eVtxStreamInputRate inputRateIN)    { def = defIN; streamIndex = streamIndexIN; inputRate=inputRateIN; numLayout=0; }

            private:
                Pipeline_def    *def;

            friend Pipeline_def;
            };                

            struct DescriptorSet
            {
            public:
                void            addCreationFlag (VkDescriptorSetLayoutCreateFlags flagIN)                   { this->flag |= flagIN; }

                                //per <usageFlags> vedi eGPUDescriptrorUsageFlag
                DescriptorSet&  add (u32 binding, eGPUDescriptrorType type, u32 count, eGPUDescriptrorUsageBitmask usageBitmaskIN)
                { 
                    assert(numDescriptor<GOSGPU__NUM_MAX_DESCRIPTOR_PER_SET);
                    list[numDescriptor].binding = binding;
                    list[numDescriptor].descrType = type;
                    list[numDescriptor].count = count;
                    list[numDescriptor].usageBitmask = usageBitmaskIN;
                    numDescriptor++;
                    return *this;
                }
                Pipeline_def&   endDescriptorSet()                                                          { return *def; }


            public:
                VkDescriptorSetLayoutCreateFlags flag;
                u32             numDescriptor;
                Descriptor      list[GOSGPU__NUM_MAX_DESCRIPTOR_PER_SET];

            private:
                                DescriptorSet()                                                                 { }
                                ~DescriptorSet()                                                                { }
                void            priv_setup(Pipeline_def *defIN, VkDescriptorSetLayoutCreateFlags flagIN)        { def=defIN; flag=flagIN; numDescriptor=0; for (u32 i=0;i<GOSGPU__NUM_MAX_DESCRIPTOR_PER_SET;i++) { list[i].reset(); } }

            private:
                Pipeline_def    *def;

            friend Pipeline_def;
            };

			struct AlphaBlend
			{
				bool enabled;
				eBlendFactor color_srcFactor;
				eBlendFactor color_dstFactor;
				eBlendOp 	color_op;
				eBlendFactor alpha_srcFactor;
				eBlendFactor alpha_dstFactor;
				eBlendOp alpha_op;

				void reset()						{ enabled = false; color_srcFactor = alpha_srcFactor = eBlendFactor::ONE; color_dstFactor = alpha_dstFactor = eBlendFactor::ZERO; color_op = alpha_op = eBlendOp::ADD; }
			};

        public:
            Pipeline_def&   reset()
            {
                numPushConst = 0;
                for (u32 i=0; i<GOSGPU__NUM_MAX_PUSH_CONSTANT_PER_PIPELINE; i++)
                    pushConstList[i].reset();

                numDescrSet = 0;
                numShader = 0;
                numVtxStream = 0;
                cullMode = eCullMode::CCW;
                drawPrimitive = eDrawPrimitive::trisList;
                bWireframe = false;

                zbuffer_flag.zero();
                zbuffer_format = eImageFormat::_DEPTH_BEST;
                zbuffer_cmpFn = eZFunc::LESS;
                zbuffer_clearCol.depth = 1; zbuffer_clearCol.stencil = 0;
                
                numRT = 0;
				alphaBlend.reset();
                return *this;
            }


            Pipeline_def&   set_cullMode (eCullMode m)                                                          { cullMode = m; return *this; }
            Pipeline_def&   set_drawPrimitive (eDrawPrimitive p)                                                { drawPrimitive = p; return *this; }
            Pipeline_def&   enable_wireframe()                                                                  { bWireframe = true; return *this; }

			Pipeline_def&   enable_alphablend(eBlendFactor color_srcFactor, eBlendFactor color_dstFactor, eBlendOp color_op,
											  eBlendFactor alpha_srcFactor, eBlendFactor alpha_dstFactor, eBlendOp alpha_op) { alphaBlend.enabled=true; alphaBlend.color_srcFactor=color_srcFactor; alphaBlend.color_dstFactor=color_dstFactor; alphaBlend.color_op=color_op; alphaBlend.alpha_srcFactor=alpha_srcFactor; alphaBlend.alpha_dstFactor=alpha_dstFactor; alphaBlend.alpha_op=alpha_op; return *this; }


            Pipeline_def&   zbuffer_define (eImageFormat fmt, bool zwriteIN=true, eZFunc zfuncIN=eZFunc::LESS)
            { 
                assert (gos::utils::isFormatWithDepth(fmt) || fmt==eImageFormat::_DEPTH_BEST); 
                zbuffer_flag.set(ZBUFFER_FLAG__ENABLED);
                zbuffer_format=fmt; 
                if (zwriteIN) zbuffer_flag.set(ZBUFFER_FLAG__ZWRITE_ENABLED);
                zbuffer_cmpFn=zfuncIN; 
                return *this; 
            }
            Pipeline_def&   zbuffer_allow_depthTestEnablingDisabling()                                          { zbuffer_flag.set(ZBUFFER_FLAG__ALLOW_DEPTH_TEST_ENABLE_DISABLE); return *this; }
            Pipeline_def&   zbuffer_allow_depthWriteEnablingDisabling()                                         { zbuffer_flag.set(ZBUFFER_FLAG__ALLOW_DEPTH_WRITE_ENABLE_DISABLE); return *this; }

            Pipeline_def&   rt_add (eImageFormat fmt)                                                           { assert (numRT < GOSGPU__NUM_MAX_ATTACHMENT); renderTargetFormat[numRT] = fmt; numRT++; return *this; }

            Pipeline_def&   shader_add (const GPUShaderHandle &handle)                                          { assert (numShader < GOSGPU__NUM_MAX_SHADER_PER_PIPELINE); shaderHandleList[numShader++] = handle; return *this; }

            Pipeline_def&   pushConst_add (u16 offset, u16 sizeInByte, eShaderTypeBitmask shaderTypeBitmask)
            {
                assert (numPushConst < GOSGPU__NUM_MAX_PUSH_CONSTANT_PER_PIPELINE);
                pushConstList[numPushConst].offset = offset;
                pushConstList[numPushConst].sizeInByte = sizeInByte;
                pushConstList[numPushConst].shaderTypeBitmask = shaderTypeBitmask;
                numPushConst++;
                return *this;
            }

            DescriptorSet&  descriptorset_add (VkDescriptorSetLayoutCreateFlags flag=0)                         { assert (numDescrSet < GOSGPU__NUM_MAX_DESCRIPTOR_SETS); descriptorSetList[numDescrSet].priv_setup (this, flag); return descriptorSetList[numDescrSet++]; }
                    
            VtxStream&      vtxStream_add (eVtxStreamInputRate inputRateIN)                                     { assert (numVtxStream<GOSGPU__NUM_MAX_VXTDECL_STREAM); vtxStreamList[numVtxStream].priv_setup(this, numVtxStream, inputRateIN); return vtxStreamList[numVtxStream++]; }



            //query
            bool    zbuffer_is_enabled() const                                  { return zbuffer_flag.isBitSet(ZBUFFER_FLAG__ENABLED); }
            bool    zbuffer_is_write_enabled() const                            { return zbuffer_flag.isBitSet(ZBUFFER_FLAG__ZWRITE_ENABLED); }
            bool    zbuffer_is_depthTestEnablingDisabling_enabled() const       { return zbuffer_flag.isBitSet(ZBUFFER_FLAG__ALLOW_DEPTH_TEST_ENABLE_DISABLE); }
            bool    zbuffer_is_depthWriteEnablingDisabling_enabled() const      { return zbuffer_flag.isBitSet(ZBUFFER_FLAG__ALLOW_DEPTH_WRITE_ENABLE_DISABLE); }
			bool 	alphablend_is_enabled() const 								{ return alphaBlend.enabled; }


        public:
            u32             numPushConst;
            PushConst       pushConstList[GOSGPU__NUM_MAX_PUSH_CONSTANT_PER_PIPELINE];

            u32             numDescrSet;
            DescriptorSet   descriptorSetList[GOSGPU__NUM_MAX_DESCRIPTOR_SETS];
            
            u32             numShader;
            GPUShaderHandle shaderHandleList[GOSGPU__NUM_MAX_SHADER_PER_PIPELINE];

            u32             numVtxStream;
            VtxStream       vtxStreamList[GOSGPU__NUM_MAX_VXTDECL_STREAM];

            eCullMode       cullMode;
            eDrawPrimitive  drawPrimitive;
            bool            bWireframe;

            Flag8           zbuffer_flag;
            eImageFormat    zbuffer_format;
            eZFunc          zbuffer_cmpFn;                              //valido solo se zbIndex != 0xff
            sZBClearValue   zbuffer_clearCol;

            u32             numRT;
            eImageFormat    renderTargetFormat[GOSGPU__NUM_MAX_ATTACHMENT];
			AlphaBlend		alphaBlend;

        }; //Pipeline_def


    } //namespace gpu
} //namespace gos

#endif //#define _gosGPUPipe2_pipeline_def_h_

