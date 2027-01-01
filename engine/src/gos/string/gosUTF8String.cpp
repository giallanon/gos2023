#include "gosUTF8String.h"
#include "../gos.h"


using namespace gos;

//*******************************************
UTF8String_impl::UTF8String_impl (u8 *default_bufferIN, u32 size_of_default_buffer, Allocator *allocatorIN)
{
	if (NULL == allocatorIN)
		allocatorIN = gos::get_scrap_allocator();
	buffer.setup_with_base (default_bufferIN, size_of_default_buffer, allocatorIN);

	curSize = 0;
	priv_add_0x00_at_end();
}

//*******************************************
UTF8String_impl::~UTF8String_impl()
{
	buffer.unsetup();
}

//*******************************************
void UTF8String_impl::prealloc(u32 size)
{
	buffer.grow_up_to(size);
}

//*******************************************
void UTF8String_impl::append (const UTF8String_impl &b, u32 lenInByte)
{
    if (u32MAX == lenInByte)
        append(b.get_buffer(), b.curSize);
    else
        append(b.get_buffer(), lenInByte);
}

//*******************************************
void UTF8String_impl::priv_add_0x00_at_end()
{
	u8 u = 0x00;
	buffer.write (&u, curSize, 1, false);
}

//*******************************************
void UTF8String_impl::append (const char *b, u32 lenInBytes)
{
	if (lenInBytes == 0)
		return;
	if (NULL == b)
		return;
	if (u32MAX == lenInBytes)
		lenInBytes = string::utf8::length_in_byte(b);
	if (0 == lenInBytes)
		return;

	prealloc (curSize + lenInBytes + 1);

	buffer.write (b, curSize, lenInBytes, true);
	curSize += lenInBytes;
	priv_add_0x00_at_end();
}

//*******************************************
void UTF8String_impl::insert_spaces (u32 numSpaceToInsert)
{
	if (0 == numSpaceToInsert)
		return;

	prealloc (curSize + numSpaceToInsert + 1);

	u8 *p = buffer._get_pointer(curSize);
	memset (p, ' ', numSpaceToInsert);
	curSize += numSpaceToInsert;
	priv_add_0x00_at_end();
}

//*******************************************
i32 UTF8String_impl::find_first (const gos::UTF8Char &ch, u32 startIndex) const
{
	if (startIndex >= curSize)
		return -1;

	string::utf8::Iter iter;
	iter.setup (get_buffer(), startIndex, curSize - startIndex);

	UTF8Char c;
	while (!(c = iter.getCurChar()).isEOF())
	{
		if (c == ch)
			return (i32)(startIndex + iter.getCursorPos());
		iter.advanceOneChar();
	}
	return -1;
}

//*******************************************
int UTF8String_impl::compare (const UTF8String_impl &b) const
{
	if (0 == length_in_byte())
	{
		if (0 == b.length_in_byte())
			return 0;
		return -1;
	}
	if (0 == b.length_in_byte())
		return 1;
	return strcmp (get_buffer(), b.get_buffer());
}

//*******************************************
bool UTF8String_impl::is_equal_to (const UTF8String_impl &b, bool bCaseSensitive) const
{
	if (curSize != b.curSize)
		return false;
	if (curSize == 0)
		return true;
	return string::utf8::areEqualWithLen (get_buffer(), b.get_buffer(), bCaseSensitive, curSize);
}

//*******************************************
bool UTF8String_impl::is_equal_to (const char *b, bool bCaseSensitive) const
{
	if (curSize == 0)
	{
		if (NULL == b || b[0] == 0x00)
			return true;
		return false;
	}

	if (NULL == b || b[0] == 0x00)
		return false;
	
	const u32 lenB = string::utf8::length_in_byte (b);
	if (lenB != curSize)
		return false;
	return string::utf8::areEqualWithLen (get_buffer(), b, bCaseSensitive, curSize);
}

//*******************************************
bool UTF8String_impl::is_equal_to_with_len (const UTF8String_impl &b, u32 lenInBytes, bool bCaseSensitive) const
{
	if (curSize < lenInBytes)
		return false;
	if (b.curSize < lenInBytes)
		return false;
	return string::utf8::areEqualWithLen (get_buffer(), b.get_buffer(), bCaseSensitive, lenInBytes);
}

//*******************************************
bool UTF8String_impl::is_equal_to_with_len (const char *b, u32 lenInBytes, bool bCaseSensitive) const
{
	if (curSize < lenInBytes)
		return false;


	const u32 lenB = string::utf8::length_in_byte (b);
	if (lenB < lenInBytes)
		return false;
	
	return string::utf8::areEqualWithLen (get_buffer(), b, bCaseSensitive, lenInBytes);
}

//*******************************
void UTF8String_impl::trimL()
{
	if (length_in_byte() == 0)
		return;

	char *my_str = reinterpret_cast<char*>( buffer._get_pointer(0) );
	u32 i = 0;
	while (my_str[i]==' ')
		++i;
	if (0x00 == my_str[i])
		clear();
	else
	{
		if (i>0)
		{
			memmove (my_str, &my_str[i], curSize -i);
			curSize -= i;
			my_str[curSize] = 0;
		}
	}
}

//*******************************
void UTF8String_impl::trimR()
{
	if (length_in_byte() == 0)
		return;

	char *my_str = reinterpret_cast<char*>( buffer._get_pointer(0) );
	u32 i = curSize -1;
	while (i>0 && my_str[i]==' ')
		--i;
	if (my_str[i]==' ')
		curSize = i;
	else
		curSize = i+1;
	my_str[curSize] = 0;
}

//*******************************
void UTF8String_impl::sanitize_path()
{
	if (curSize == 0)
		return;
	char *my_str = reinterpret_cast<char*>( buffer._get_pointer(0) );
	gos::fs::path_sanitize_in_place (my_str, curSize);
	curSize = gos::string::utf8::length_in_byte(my_str);	
}

//*******************************
void UTF8String_impl::escape()
{
	if (0 == curSize)
		return;

	char *my_str = reinterpret_cast<char*>( buffer._get_pointer(0) );
	const u32 temp_size = 4 + gos::string::utf8::calcEscapedSeqLength (my_str, curSize);
	char *temp = GOSALLOC_SCRAPT(char*, temp_size);
	gos::string::utf8::escape (temp, temp_size, my_str, curSize);
	
	clear();
	append(temp);
	
	GOSFREE_SCRAP(temp);
}

//*******************************
void UTF8String_impl::unescape()
{
	if (0 == curSize)
		return;
	char *my_str = reinterpret_cast<char*>( buffer._get_pointer(0) );
	curSize = gos::string::utf8::unescapeInPlace(my_str, curSize);
}

//*******************************
void UTF8String_impl::escape_to (UTF8String_impl *out) const
{
	if (0 == curSize)
	{
		out->clear();
		return;
	}

	char *my_str = reinterpret_cast<char*>( buffer._get_pointer(0) );
	const u32 newSize = 4 + gos::string::utf8::calcEscapedSeqLength (my_str, curSize);
	
	out->prealloc(newSize);
	char *out_str = reinterpret_cast<char*>( out->buffer._get_pointer(0) );
	out->curSize = gos::string::utf8::escape (out_str, newSize, my_str, curSize);
}

//*******************************
void UTF8String_impl::unescape_to (UTF8String_impl *out) const
{
	if (0 == curSize)
	{
		out->clear();
		return;
	}

	const u32 newSize = curSize;
	out->prealloc(newSize);
	char *out_str = reinterpret_cast<char*>( out->buffer._get_pointer(0) );
	out->curSize = gos::string::utf8::unescape (out_str, newSize, get_buffer(), curSize);
}

//*******************************
void UTF8String_impl::fill_row_until_column (u32 column, char filler)
{
	//a partire da buffer[curSize], vado indietro fino a trovare l'inizio di questa riga
	char *my_str = reinterpret_cast<char*>( buffer._get_pointer(0) );

	u32 ctFirstCharOfRow = curSize;
	while (ctFirstCharOfRow)
	{
		if (my_str[ctFirstCharOfRow] == '\n')
		{	
			ctFirstCharOfRow++;
			break;
		}

		ctFirstCharOfRow--;
	}

	//il primo carattere della riga inizia in buffer[ct]
	const u32 ctlastCharOfRow = curSize;
	u32 rowSize = ctlastCharOfRow - ctFirstCharOfRow;
	while (rowSize++ < column)
	{
		append(filler);
	}
	
}

