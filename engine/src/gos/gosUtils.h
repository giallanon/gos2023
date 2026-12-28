#ifndef _gosUtils_h_
#define _gosUtils_h_
#include "gosEnumAndDefine.h"

namespace gos
{
    namespace utils
    {
        bool stringIsTrueOrFalse (const char *val, bool *out);

        const char* enumToString (eSocketError s);
        const char*	enumToString (const eDataFormat e);
        const char*	enumToString (const eImageFormat e);
        const char*	enumToString (const eImageTiling e);
        const char*	enumToString (const eImageLayout e);
        const char*	enumToString (const eAttachmentLoadOp e);
        const char*	enumToString (const eAttachmentStoreOp e);
        const char*	enumToString (const eZFunc e);
        const char*	enumToString (const eStencilOp e);
        const char*	enumToString (const eStencilFunc e);
        const char*	enumToString (const eCullMode e);
        const char*	enumToString (const eDrawPrimitive e);
        const char*	enumToString (const eGPUDescriptrorType s);
		const char* enumToString (const eBlendFactor s);
		const char* enumToString (const eBlendOp s);

        bool stringToEnum (const char *str, eImageFormat *out);
        bool stringToEnum (const char *str, eImageLayout *out);
        bool stringToEnum (const char *str, eAttachmentLoadOp *out);
        bool stringToEnum (const char *str, eAttachmentStoreOp *out);
        bool stringToEnum (const char *str, eZFunc *out);
        bool stringToEnum (const char *str, eStencilOp *out);
        bool stringToEnum (const char *str, eStencilFunc *out);
        bool stringToEnum (const char *str, eCullMode *out);
        bool stringToEnum (const char *str, eDrawPrimitive *out);
		bool stringToEnum (const char *str, eBlendFactor *out);
		bool stringToEnum (const char *str, eBlendOp *out);

		u16 	        getFormatSize (const eImageFormat fmt);
		bool 	        isFormatWithDepth (const eImageFormat fmt);
		bool 	        isFormatWithStencil (const eImageFormat fmt);
        
        /* ritorna il numero di bytes necessari a contenere la rappresentazione
         * in base64 di dei primi [sizeInBytesOfIn] di [in] */
        size_t      base64_howManyBytesNeededForEncoding (size_t sizeInBytesOfBufferToEncode);

        /* prende i primi [sizeInBytesOfIn] di [in] e li converte nella rappresentazione in base64.
         * Mette il risultato in out appendendo un 0x00 a fine buffer.
         *
         * Ritorna false se [sizeOfOutInBytes] non è suff ad ospitare la conversione */
        bool        base64_encode (void *out, u32 sizeOfOutInBytes, const void *in, u32 sizeInBytesOfIn);

        int         base64_decode (u8 *binary, u32 *binary_length, const char *base64IN, u32 sizeInBytesOfbase64IN);


        u8          simpleChecksum8_calc (const void *bufferIN, u32 lenInBytes);

        u16         simpleChecksum16_calc (const void *bufferIN, u32 lenInBytes);

        /* Dato un buffer [in], mette in [out] un hash di 20 byte secondo l'algoritmo sha1
         * [out] deve essere di almeno 20 bytes */
        bool        sha1 (void *out, u32 sizeOfOutInBytes, const void *in, u32 sizeInBytesOfIn);

        u32         crc32 (const void *buffer, u32 sizeOfBuffer);
        u32         crc32 (const char *str);

        inline u32  calcNextMultipleOf8 (u32 num)                                                   { const u32 pad = (num % 8); if (0 == pad) return num; return num + 8-pad; }
        inline u32  calcNextMultipleOf4 (u32 num)                                                   { const u32 pad = (num % 4); if (0 == pad) return num; return num + 4-pad; }
        inline u32  calcClosestPowerOf2 (u32 num)                                                   { return GOS_NEXT_POWER_OF_TWO<u32>(num); }
                    //ritorna la potenza del 2 piu' vicina e che sia maggiore uguale a num

        void        format_time_msec_as_HHMMSSMS (u64 time_msec, char *out, u32 sizeof_out, char time_sep = 0x00);

        /**
        * @brief    bubbleSort()
        *           dato un array <list> di <num_elem>, fa il bubblesort usando cmpFn(const T *a, const T *b)
        */
                template<typename T, typename LAMBDA>
        void    bubbleSort (T *list, u32 num_elem, LAMBDA&& cmpFn)
                {
                    if (num_elem < 2)
                        return;

                    bool bEsci = false;
                    while (bEsci == false)
                    {
                        num_elem--;
                        bEsci = true;
                        for (u32 i=0; i<num_elem; i++)
                        {
                            if (cmpFn(&list[i], &list[i+1]))
                            {
                                bEsci = false;
                                GOSSWAP(list[i], list[i+1]);
                            }
                        }
                    }
                }

        /**********************************************************
         * Buffer read/write
         * 
         */
		u8	        bufferWriteU64(u8 *buffer, u64 val);
        u8	        bufferWriteU64_LSB_MSB (u8 *buffer, u64 val);
		u8	        bufferWriteI64(u8 *buffer, i64 val);
        u8	        bufferWriteI64_LSB_MSB (u8 *buffer, i64 val);

        inline u8	bufferWriteU32(u8 *buffer, u32 val)			                { buffer[0] = (u8)((val & 0xFF000000) >> 24); buffer[1] = (u8)((val & 0x00FF0000) >> 16); buffer[2] = (u8)((val & 0x0000FF00) >> 8); buffer[3] = (u8)(val & 0x000000FF); return 4; }
        inline u8	bufferWriteU32_LSB_MSB (u8 *buffer, u32 val)                { buffer[3] = (u8)((val & 0xFF000000) >> 24); buffer[2] = (u8)((val & 0x00FF0000) >> 16); buffer[1] = (u8)((val & 0x0000FF00) >> 8); buffer[0] = (u8)(val & 0x000000FF); return 4; }
        inline u8	bufferWriteI32(u8 *buffer, i32 val)			                { buffer[0] = (u8)((val & 0xFF000000) >> 24); buffer[1] = (u8)((val & 0x00FF0000) >> 16); buffer[2] = (u8)((val & 0x0000FF00) >> 8); buffer[3] = (u8)(val & 0x000000FF); return 4; }
        inline u8	bufferWriteI32_LSB_MSB (u8 *buffer, i32 val)                { buffer[3] = (u8)((val & 0xFF000000) >> 24); buffer[2] = (u8)((val & 0x00FF0000) >> 16); buffer[1] = (u8)((val & 0x0000FF00) >> 8); buffer[0] = (u8)(val & 0x000000FF); return 4; }
		
		inline u8	bufferWriteU24(u8 *buffer, u32 val)			                { buffer[0] = (u8)((val & 0x00FF0000) >> 16); buffer[1] = (u8)((val & 0x0000FF00) >> 8); buffer[2] = (u8)(val & 0x000000FF); return 3; }
        inline u8	bufferWriteU24_LSB_MSB (u8 *buffer, u32 val)                { buffer[2] = (u8)((val & 0x00FF0000) >> 16); buffer[1] = (u8)((val & 0x0000FF00) >> 8); buffer[0] = (u8)(val & 0x000000FF); return 3; }

        inline u8	bufferWriteU16(u8 *buffer, u16 val)			                { buffer[0] = (u8)((val & 0xFF00) >> 8); buffer[1] = (u8)(val & 0x00FF); return 2; }
		inline u8	bufferWriteU16_LSB_MSB(u8 *buffer, u16 val)                 { buffer[1] = (u8)((val & 0xFF00) >> 8); buffer[0] = (u8)(val & 0x00FF); return 2; }
        inline u8	bufferWriteI16(u8 *buffer, i16 val)			                { buffer[0] = (u8)((val & 0xFF00) >> 8); buffer[1] = (u8)(val & 0x00FF); return 2; }
		inline u8	bufferWriteI16_LSB_MSB(u8 *buffer, i16 val)                 { buffer[1] = (u8)((val & 0xFF00) >> 8); buffer[0] = (u8)(val & 0x00FF); return 2; }

        inline u8	bufferWriteU8(u8 *buffer, u8 val)	                        { buffer[0] = val; return 1; }
		
        u8          bufferWriteF32(u8 *buffer, f32 val);


		u64	        bufferReadU64(const u8 *buffer);
        u64	        bufferReadU64_LSB_MSB (const u8 *buffer);
        inline u32	bufferReadU64(const u8 *buffer, u64 *out)                   { assert(NULL!=out); *out=bufferReadU64(buffer); return 8; }
        inline i64	bufferReadI64(const u8 *buffer)				                { return static_cast<i64>(bufferReadU64(buffer)); }
		inline i64	bufferReadI64_LSB_MSB(const u8 *buffer)		                { return static_cast<i64>(bufferReadU64_LSB_MSB(buffer)); }

        inline u32	bufferReadU32(const u8 *buffer)				                { return (((u32)buffer[0]) << 24) | (((u32)buffer[1]) << 16) | (((u32)buffer[2]) << 8) | ((u32)buffer[3]); }
        inline u32	bufferReadU32(const u8 *buffer, u32 *out)                   { assert(NULL!=out); *out=bufferReadU32(buffer); return 4; }
        inline u32	bufferReadU32_LSB_MSB(const u8 *buffer)                     { return (((u32)buffer[3]) << 24) | (((u32)buffer[2]) << 16) | (((u32)buffer[1]) << 8) | ((u32)buffer[0]); }
        inline i32	bufferReadI32(const u8 *buffer)				                { return static_cast<i32>(bufferReadU32(buffer)); }
		inline i32	bufferReadI32_LSB_MSB(const u8 *buffer)		                { return static_cast<i32>(bufferReadU32_LSB_MSB(buffer)); }
        
        inline u32	bufferReadU24(const u8 *buffer)				                { return (((u32)buffer[0]) << 16) | (((u32)buffer[1]) << 8) | ((u32)buffer[2]); }
        inline u32	bufferReadU24_LSB_MSB(const u8 *buffer)                     { return (((u32)buffer[2]) << 16) | (((u32)buffer[1]) << 8) | ((u32)buffer[0]); }

        inline u16	bufferReadU16(const u8 *buffer)				                { return (((u16)buffer[0]) << 8) | ((u16)buffer[1]); }
        inline u32	bufferReadU16(const u8 *buffer, u16 *out)                   { assert(NULL!=out); *out=bufferReadU16(buffer); return 2; }
		inline u16	bufferReadU16_LSB_MSB(const u8 *buffer)		                { return (((u16)buffer[1]) << 8) | ((u16)buffer[0]); }
        inline i16	bufferReadI16(const u8 *buffer)				                { return static_cast<i16>(bufferReadU16(buffer)); }
		inline i16	bufferReadI16_LSB_MSB(const u8 *buffer)		                { return static_cast<i16>(bufferReadU16_LSB_MSB(buffer)); }

        f32	        bufferReadF32 (const u8 *buffer);        
    }

} //namespace gos

#endif //_gosUtils_h_