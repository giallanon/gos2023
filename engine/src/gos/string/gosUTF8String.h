#ifndef _gosUTF8String_h_
#define _gosUTF8String_h_
#include <stdio.h>
#include "../gosString.h"
#include "../gosBufferLinear.h"
#include "../gosArray.h"

namespace gos
{
	class STRFMT
	{
	public:
		STRFMT (const char *format, ...)
		{
			va_list argptr;
			va_start (argptr, format); 
			vsnprintf (temp, sizeof(temp), format, argptr);
			va_end (argptr);
		}

	public:
		char temp[128];		
	};


	/***************************************************************
	 * @brief	UTF8String_impl
	 *			A meno che non sia specificato diversamente nel costruttore, di default
	 *			usa gos::get_scrap_allocator() */
	class UTF8String_impl
	{
	public:
							UTF8String_impl (u8 *default_buffer, u32 size_of_default_buffer, Allocator *allocator);
		virtual 			~UTF8String_impl();

		void 				prealloc(u32 size);

							//================================================ assign
		void				clear()																		{ curSize = 0; priv_add_0x00_at_end(); }
		void				set_from (const UTF8String_impl &b, u32 lenInByte=u32MAX)					{ clear(); append(b, lenInByte); }
		void				set_from (const char *b, u32 lenInByte=u32MAX)								{ clear(); append(b, lenInByte); }

		UTF8String_impl&	operator= (const UTF8String_impl &b)										{ if (this != &b) { clear(); append(b); } return *this; }
		UTF8String_impl&	operator= (const char *b)													{ clear(); append(b); return *this; }

							//================================================ append
		void				append (const UTF8String_impl &b, u32 lenInByte = u32MAX);
		void				append (const char *b, u32 lenInByte = u32MAX);
		void				append (const UTF8Char &b)													{ append ((const char*)b.data, b.length()); }
		void				append (const char c)														{ const char cc[2] = { c, 0 }; append(cc, 1); }
		void				append (unsigned char c)													{ char buf[4];  sprintf_s (buf, sizeof(buf), "%u", c); append (buf, (u32)strlen(buf)); }
		void				append (int c)																{ char buf[32]; sprintf_s (buf, sizeof(buf), "%d", c); append (buf, (u32)strlen(buf)); }
		void				append (unsigned int c)														{ char buf[32]; sprintf_s (buf, sizeof(buf), "%u", c); append (buf, (u32)strlen(buf)); }
		void				append (f32 c)																{ char buf[32]; sprintf_s (buf, sizeof(buf), "%f", c); append (buf, (u32)strlen(buf)); }
#ifdef GOS_PLATFORM__WINDOWS
		void				append (long c)																{ char buf[32]; sprintf_s (buf, sizeof(buf), "%d", c); append (buf, (u32)strlen(buf)); }
		void				append (unsigned long c)													{ char buf[32]; sprintf_s (buf, sizeof(buf), "%u", c); append (buf, (u32)strlen(buf)); }
		void				append(u64 i)																{ char buf[64]; sprintf_s(buf, sizeof(buf), "%I64u", i); append(buf, (u32)strlen(buf)); }
		void				append(i64 i)																{ char buf[64]; sprintf_s(buf, sizeof(buf), "%I64i", i); append(buf, (u32)strlen(buf)); }
#else
		void				append (u64 i)																{ char buf[64]; sprintf_s (buf, sizeof(buf),"%" PRIu64,i); append (buf, (u32)strlen(buf)); }
		void				append (i64 i)																{ char buf[64]; sprintf_s (buf, sizeof(buf),"%" PRIi64,i); append (buf, (u32)strlen(buf)); }
#endif
		void 				append (const STRFMT &num)													{ append (num.temp); }

		//================================================ utils
		int 				compare (const UTF8String_impl &b) const;
		bool				is_equal_to (const UTF8String_impl &b, bool bCaseSensitive) const;
		bool				is_equal_to (const char* b, bool bCaseSensitive) const;
		bool				is_equal_to_with_len (const UTF8String_impl &b, u32 lenInBytes, bool bCaseSensitive) const;
		bool				is_equal_to_with_len (const char *b, u32 lenInBytes, bool bCaseSensitive) const;
		i32					find_first (const gos::UTF8Char &ch, u32 startIndex = 0) const;
		void				trim()																		{ trimR(); trimL(); }
		void				trimL();
		void				trimR();
		void				sanitize_path();
		void				escape();
		void				unescape();
		void				escape_to (UTF8String_impl *out) const;
		void				unescape_to (UTF8String_impl *out) const;
		void 				insert_spaces (u32 numSpaceToInsert);
		
							//aggiunge N <filler> fino a che la riga corrente non raggiunge la dimensione <column>
		void 				fill_row_until_column (u32 column, char filler=' ');

		//================================================ query
		u32					length_in_byte() const														{ return curSize; }
		const char*			get_buffer() const															{ return reinterpret_cast<const char*>( buffer._get_pointer(0) ); }
		u32					get_total_size_allocated() const											{ return buffer.get_total_size_allocated(); }


	private:
		void 				priv_add_0x00_at_end();

	private:
		BufferLinear		buffer;
		u32 				curSize;
	};


	/***************************************************************
	 * @brief	UTF8StringT
	 *			A meno che non sia specificato diversamente nel costruttore, di default utilizzato gos::get_scrap_allocator()
	 *			Ha un buffer statico di <DEFAULT_BUFFER_SIZE> superati i quali comincia ad allocare usando <allocator>
	 *
	 * 			La class UTFString e' un typedef per UTF8StringT<256>
	 */
	template<int DEFAULT_BUFFER_SIZE>
	class UTF8StringT : public UTF8String_impl
	{
	public:
		using ME = UTF8StringT<DEFAULT_BUFFER_SIZE>;
	public:
						UTF8StringT(Allocator *allocatorIN = NULL) : UTF8String_impl(stack_buffer, sizeof(stack_buffer), allocatorIN)	{ }
						UTF8StringT(const char *str) : UTF8String_impl(stack_buffer, sizeof(stack_buffer), NULL)						{ set_from(str); }

						// UTF8StringT(const ME &b) : UTF8String_impl(stack_buffer, sizeof(stack_buffer), b.buffer.get_allocator())				{ append(b); }
						// UTF8StringT(const UTF8String_impl &b) : UTF8String_impl(stack_buffer, sizeof(stack_buffer), b.buffer.get_allocator())	{ append(b); }

						
						template<class UTF8StrB>
		u32				explode (const UTF8Char &cTofind, Array<UTF8StrB> &out) const
		{
			if (length_in_byte() == 0)
				return 0;

			u32 nStartElem = out.get_num();
			u32 nFound = 0;
			u32 iStartByte = 0;
			
			const char *my_str = get_buffer();
			string::utf8::Iter src;
			src.setup (my_str, 0, length_in_byte());
			
			while (string::utf8::advanceUntil (src, &cTofind, 1))
			{
				out[nStartElem++].set_from (&my_str[iStartByte], src.getCursorPos() - iStartByte);
				++nFound;

				src.advanceOneChar();
				iStartByte = src.getCursorPos();
			}
			

			if (iStartByte < length_in_byte())
			{
				const u32 bytesToCopy = length_in_byte() - iStartByte;
				out[nStartElem].set_from (&my_str[iStartByte], bytesToCopy);
				++nFound;
			}

			return nFound;
		}		

		// 				template<class UTF8StrB>
		// ME&				operator= (const UTF8StrB &b)											{ if (this != &b) { clear(); append(b); } return *this; }
		// ME&				operator= (const char *b)												{ clear(); append(b); return *this; }

						template<class UTF8StrB>
		friend	ME&		operator<<  (ME &me, const UTF8StrB &b)									{ me.append (b); return me; }	
		friend	ME&		operator<<  (ME &me, const char *b)										{ me.append (b); return me; }
		friend	ME&		operator<<  (ME &me, const UTF8Char &b)									{ me.append (b); return me; }
		friend	ME&		operator<<  (ME &me, char b)											{ me.append (b); return me; }
		friend	ME&		operator<<  (ME &me, unsigned char b)									{ me.append (b); return me; }
		friend	ME&		operator<<  (ME &me, int b)												{ me.append (b); return me; }
		friend	ME&		operator<<  (ME &me, unsigned int b)									{ me.append (b); return me; }
		friend	ME&		operator<<  (ME &me, f32 b)												{ me.append (b); return me; }
#ifdef GOS_PLATFORM__WINDOWS
		friend	ME&		operator<<  (ME &me, long b)											{ me.append (b); return me; }
		friend	ME&		operator<<  (ME &me, unsigned long b)									{ me.append (b); return me; }
#endif
		friend	ME&		operator<<  (ME &me, u64 b)												{ me.append (b); return me; }
		friend	ME&		operator<<  (ME &me, i64 b)												{ me.append (b); return me; }
		friend	ME&		operator<<  (ME &me, const STRFMT &b)									{ me.append (b.temp); return me; }


		ME& 			operator<<= (const char *b)												{ append(b); ; return *this; }

	private:
		u8 	stack_buffer[DEFAULT_BUFFER_SIZE];
	};

	
	/***************************************************************
	 * @brief	UTF8String
	 */
	typedef UTF8StringT<256>	UTF8String;


}//namespace gos
#endif //_gosUTF8String_h_