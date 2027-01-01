#include "gosFS_FSSpecialPathResolver.h"
#include "gos.h"
#include "gosString.h"

using namespace gos;


//*********************************************
void fs::SpecialPathResolver::setup (gos::Allocator *allocatorIN)
{
    allocator = allocatorIN;
    listString.setup (allocator, 32);
}

//*********************************************
void fs::SpecialPathResolver::unsetup()
{
    if (NULL == allocator)
        return;

    const u32 n= listString.get_num();
    for (u32 i=0; i<n; i++)
    {
        GOSFREE(allocator, listString[i].alias);    
        GOSFREE(allocator, listString[i].realPathNoSlash);
    }
    listString.unsetup();
    
    allocator = NULL;
}

//*********************************************
void fs::SpecialPathResolver::remove_alias (const char *alias)
{
    const u32 index = priv_findAliasIndex(&alias[1]);
    if (u32MAX == index)
        return;

    GOSFREE(allocator, listString[index].alias);    
    GOSFREE(allocator, listString[index].realPathNoSlash);
    listString.removeAndSwapWithLast(index);    
}


//*********************************************
bool fs::SpecialPathResolver::add_alias (const char *alias, const char *realPathNoSlash) 
{
    assert (alias[0] == '@');

    const sAlias *s = priv_findAlias(&alias[1]);
    if (NULL != s)
    {
        gos::logger::err ("fs::add_alias(%s,%s) => alias already exists and point to %s\n", alias, realPathNoSlash, s->realPathNoSlash);
        return false;
    }


    const u32 n = listString.get_num();
    listString[n].alias = string::utf8::allocStr (gos::get_sys_heap_allocator(), &alias[1]);
    listString[n].realPathNoSlash = string::utf8::allocStr (gos::get_sys_heap_allocator(), realPathNoSlash);

    fs::path_sanitize_in_place (listString[n].realPathNoSlash);
    return true;
}

//*********************************************
u32 fs::SpecialPathResolver::priv_findAliasIndex (const char *alias) const
{
    const u32 n= listString.get_num();
    for (u32 i=0; i<n; i++)
    {
        if (string::utf8::areEqual (listString(i).alias, alias, true))
            return i;
    }
    return u32MAX;
}

//*********************************************
const fs::SpecialPathResolver::sAlias* fs::SpecialPathResolver::priv_findAlias (const char *alias) const
{
    const u32 index = priv_findAliasIndex(alias);
    if (u32MAX == index)
        return NULL;
    return &listString(index);
}

//*********************************************
void fs::SpecialPathResolver::resolve (const char *path, char *out, u32 sizeof_out) const
{
    assert (out);
    assert(sizeof_out);

    if (path[0] == '@')
    {
        priv_resolve (path, out, sizeof_out);
        return;
    }

    if (fs::path_is_absolute(path))
        gos::string::utf8::spf (out, sizeof_out, "%s", path);
    else
        gos::string::utf8::spf (out, sizeof_out, "%s/%s", gos::get_app_path(), path);
}

//*********************************************
bool fs::SpecialPathResolver::priv_resolve (const char *path, char *out, u32 sizeof_out)  const
{
    string::utf8::Iter src;
    string::utf8::Iter result;

    UTF8Char closingChar('/');
    src.setup (&path[1]);
    if (string::utf8::extractValue (src, &result, &closingChar, 1))
    {
        result.copyAllStr (out, sizeof_out);
        src.advanceOneChar();

        const sAlias *s = priv_findAlias(out);
        if (NULL != s)
        {
            if (src.getCurChar().isEOF())
                sprintf_s (out, sizeof_out, "%s", s->realPathNoSlash);
            else
                sprintf_s (out, sizeof_out, "%s/%s", s->realPathNoSlash, src.getPointerToCurrentPosition());
            return true;
        }
    }

    DBGBREAK;
    return false;
}


