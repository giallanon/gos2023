#include "gos.h"
#include "gosAsset2.h"

using namespace gos;

#define GOS_ASSET2__DB_VERSION           4


//***********************************
const char* asset2::enumToString (eResType s)
{
	switch (s)
	{
    default: DBGBREAK;              return "!!eResType::ERR";
    case eResType::__DO__NOT__USE:  return "!!eResType::__DO__NOT__USE";
    case eResType::__FINISHED:      return "!!eResType::__FINISHED";
    case eResType::gosasset_d:      return "gosasset_d";
    case eResType::shader_txt:      return "shader_txt";
    case eResType::image:           return "image";
    case eResType::model_glb:       return "model_glb";
	}
}

//***********************************
const char* asset2::enumToString (eAssetType s)
{
	switch (s)
	{
    default: DBGBREAK;                  return "!!eAssetType::ERR";
    case eAssetType::vtx_shader:        return "vtx_shader";
    case eAssetType::pxl_shader:        return "pxl_shader";
    case eAssetType::pipe:              return "pipe";
    case eAssetType::tex2D:             return "tex2D";
    case eAssetType::shape:             return "shape";
    case eAssetType::materialPBR:      	return "materialPBR";
	case eAssetType::skeleton:      	return "skeleton";
	case eAssetType::model3d:      		return "model3d";
	}
}

//***********************************
const char* asset2::enumToString (eBuildResult s)
{
	switch (s)
	{
    default: DBGBREAK;                      return "!!eBuildResult::ERR";
    case eBuildResult::just_built:          return "just_built";
    case eBuildResult::was_already_built:   return "was_already_built";
    case eBuildResult::nothing_was_built:   return "nothing_was_built";
    case eBuildResult::error:               return "error";
	}
}



//************************************
static bool asset2_create_emptyDB (const char *dbFile, DBHandle &db)
{
    char s[1024];

    while (1)
    {
        if (!db::open (dbFile, &db))
            break;

        //table: version
        sprintf_s (s, sizeof(s), "CREATE TABLE version (\
ID INTEGER NOT NULL DEFAULT 1 PRIMARY KEY,\
ver UNSIGNED INT1 NOT NULL DEFAULT 0)\
");
            if (!db::exec (db, s))
                break;

            sprintf_s (s, sizeof(s), "INSERT INTO version (ID,ver) VALUES(1,%d)", GOS_ASSET2__DB_VERSION);
            if (!db::exec (db, s))
                break;


            //table: GOS_ASSET2__TABLE_RES
            sprintf_s (s, sizeof(s), "CREATE TABLE " GOS_ASSET2__TABLE_RES " (\
UID UNSIGNED INT8 NOT NULL PRIMARY KEY,\
lastTimeMod UNSIGNED INT8 NOT NULL DEFAULT 0,\
type UNSIGNED INT1 NOT NULL,\
abspath VARCHAR(512) NOT NULL)\
");
            if (!db::exec (db, s))
                break;
                

            //table: GOS_ASSET2__TABLE_DEPENDS
            sprintf_s (s, sizeof(s), "CREATE TABLE " GOS_ASSET2__TABLE_DEPENDS " (\
UID UNSIGNED INT8 NOT NULL,\
childUID UNSIGNED INT8 NOT NULL,\
PRIMARY KEY('UID','childUID'))");
        if (!db::exec (db, s))
                break;


            //table: GOS_ASSET2__TABLE_SIGNATURE
            sprintf_s (s, sizeof(s), "CREATE TABLE " GOS_ASSET2__TABLE_SIGNATURE " (\
Signature UNSIGNED INT8 NOT NULL PRIMARY KEY,\
lastTimeBuilt UNSIGNED INT8 NOT NULL\
)");
            if (!db::exec (db, s))
                break;

            //table: GOS_ASSET2__TABLE_ASSET_LIST                
            sprintf_s (s, sizeof(s), "CREATE TABLE " GOS_ASSET2__TABLE_ASSET_LIST " (\
UID UNSIGNED INT8 NOT NULL,\
UID_ini UNSIGNED INT8 NOT NULL,\
line UNSIGNED INT4 NOT NULL,\
Signature UNSIGNED INT8 NOT NULL,\
rtname VARCHAR(64) NOT NULL,\
PRIMARY KEY('UID','UID_ini','line'))");

            if (!db::exec (db, s))
                break;


            //table: GOS_ASSET2__TABLE_ALIAS
            sprintf_s (s, sizeof(s), "CREATE TABLE " GOS_ASSET2__TABLE_ALIAS " (\
alias VARCHAR(64) NOT NULL PRIMARY KEY,\
UID_ini UNSIGNED INT8 NOT NULL,\
abspath VARCHAR(512) NOT NULL)\
");
            if (!db::exec (db, s))
                break;


        //fine di while(1)
        return true;
    }

    db::close(db);
    fs::file_delete (dbFile);
    return false;
}

/************************************
 * ritorna 0 se tutto ok
 * -1 se errore fatale
 * -2 se tutto ok ma la versione del DB non matcha
 */
static int asset2_open_or_create_DB (DBHandle &db, const char *baseFolder, const char *dbName, bool bCreateANewDBIfNotExists)
{
    assert (NULL != baseFolder);
    assert (NULL != dbName);

    char fullDBFilePathAndName[1024];
    sprintf_s (fullDBFilePathAndName, sizeof(fullDBFilePathAndName), "%s/%s", baseFolder, dbName);

    if (!fs::file_exists(fullDBFilePathAndName))
    {
        if (!bCreateANewDBIfNotExists)
            return -1;
        if (!asset2_create_emptyDB(fullDBFilePathAndName, db))
            return -1;
    }
    else
    {
        if (!db::open (fullDBFilePathAndName, &db))
        {
            gos::logger::err ("asset2_open_or_create_DB(): can't open db at %s\n", fullDBFilePathAndName);
            return -1;
        }

        //verifico che la versione sia corretta
        db::RST rst;
        if (db::query (db, "SELECT ver FROM version WHERE ID=1", &rst))
        {
            if (rst.fetchRow())
            {
                if (GOS_ASSET2__DB_VERSION != rst.getValAsU32(0))
                {
					db::close(db);
                    gos::logger::warn ("asset2::asset_openDB(): wrong DB version, expected ver=%d\n", GOS_ASSET2__DB_VERSION);
                    return -2;
                }
            }
        }
    }

    return 0;
}


/*******************************************************
 * ritorna 0 se tutto ok
 * -1 se errore fatale
 * -2 se tutto ok ma la versione del DB non matcha
 */
int asset2::dbcontext_open_ex2 (const char *baseFolderIN, const char *dbName, bool bCreateANewDBIfNotExists, DBContext *out)
{
    assert (NULL != baseFolderIN);
    assert (NULL != dbName);
    assert (NULL != out);

    static const char FOLDER__ASSET_BIN[] = {"asset_bin"};
    static const char FOLDER__ASSET_SRC[] = {"asset_src"};
    if (out->is_valid())
        return -1;

    char baseFolder[1024];
    fs::resolve_path (baseFolderIN, baseFolder, sizeof(baseFolder));

    //se necessario, crea la struttura di directory
    char s[1024];
    if (bCreateANewDBIfNotExists)
    {
        sprintf_s (s, sizeof(s), "%s/%s", baseFolder, FOLDER__ASSET_BIN);
        fs::folder_create (s);

        sprintf_s (s, sizeof(s), "%s/%s", baseFolder, FOLDER__ASSET_SRC);
        fs::folder_create (s);
    }

    //apre il db o lo crea se non esiste gia'
    switch (asset2_open_or_create_DB(out->db, baseFolder, dbName, bCreateANewDBIfNotExists))
	{
	default://errore fatale
        return -1;

	case 0: //tutto ok, proseguo
		break;

	case -2: //tutto ok, ma la versione del DB non e' aggiornata, bisogna fare un rebuild all
		return -2;
		break;
	}



    out->dbName = string::utf8::allocStr (gos::get_sys_heap_allocator(), dbName);
    out->baseFolder = string::utf8::allocStr (gos::get_sys_heap_allocator(), baseFolder);
  
    
    sprintf_s (s, sizeof(s), "%s/%s", baseFolder, FOLDER__ASSET_BIN);
    out->folder_assets_bin = string::utf8::allocStr (gos::get_sys_heap_allocator(), s);
    

    sprintf_s (s, sizeof(s), "%s/%s", baseFolder, FOLDER__ASSET_SRC);
    out->folder_assets_src = string::utf8::allocStr (gos::get_sys_heap_allocator(), s);
    
    return 0; 
}

//*********************************************** 
void asset2::dbcontext_close (DBContext &ctx)
{
    if (!ctx.is_valid())
        return;

    GOSFREE_AND_NULL (gos::get_sys_heap_allocator(), ctx.baseFolder);
    GOSFREE_AND_NULL (gos::get_sys_heap_allocator(), ctx.dbName);
    GOSFREE_AND_NULL (gos::get_sys_heap_allocator(), ctx.folder_assets_bin);
    GOSFREE_AND_NULL (gos::get_sys_heap_allocator(), ctx.folder_assets_src);
    db::close (ctx.db);
}

//*******************************************************
bool asset2::dbcontext_query  (DBContext &ctx, const char *query, db::RST &in_out_rst)
{
    if (!ctx.is_valid())
    {
        logger::err ("dbcontext_query (%s) => invalid ctx\n", query);
        return false;
    }

    return db::query (ctx.db, query, &in_out_rst);
}


//********************************************************** 
bool asset2::res_createUID (eResType resTypeIN, const char *absFilenameIN, asset2::UID *out)
{
    assert (NULL != absFilenameIN);
    assert (NULL != out);
    assert (fs::path_is_absolute(absFilenameIN));

    char s[128];
    sprintf_s (s, sizeof(s), "%02d_%s", static_cast<u8>(resTypeIN), absFilenameIN);

    //crc del nome
    out->_uid = utils::crc32(s, static_cast<u32>(strlen(s)));

    //uso il terzo byte MSB per metterci il resType
    u64 resourceType = static_cast<u64>(resTypeIN);
    resourceType <<= 40;
    out->_uid |= resourceType;

    return true;
}

//********************************************************** 
bool asset2::res_insert (DBContext &ctx, eResType resTypeIN, const char *absFilenameIN, u64 lastTimeMod, UID *out_CAN_BE_NULL_uid)
{
    if (!ctx.is_valid())
    {
        logger::err ("asset2::res_insert('%s') => invalid ctx\n",  absFilenameIN);
        return false;
    }

    asset2::UID uid;
    res_createUID (resTypeIN, absFilenameIN, &uid);
    if (NULL != out_CAN_BE_NULL_uid)
        *out_CAN_BE_NULL_uid = uid;

    char s[512];
    sprintf_s (s, sizeof(s), "INSERT INTO " GOS_ASSET2__TABLE_RES " (UID,lastTimeMod,type,abspath) VALUES(%" PRIu64 ",%" PRIu64 ",%d,'%s')", 
                    uid._uid, 
                    lastTimeMod, 
                    static_cast<u8>(resTypeIN),
                    absFilenameIN);
    if (!db::exec (ctx.db, s))
    {
        logger::err ("asset2::res_insert('%s') => error inserting into table\n",  absFilenameIN);
        return false;
    }

    return true;
}

//********************************************************** 
bool asset2::res_update (DBContext &ctx, UID uid, u64 lastTimeMod)
{
    assert (uid.isAResource());

    if (!ctx.is_valid())
    {
        logger::err ("asset2::res_update(%" PRIu64 ") => invalid ctx\n",  uid._uid);
        return false;
    }

    char s[512];
    sprintf_s (s, sizeof(s), "UPDATE " GOS_ASSET2__TABLE_RES " SET lastTimeMod=%" PRIu64 " WHERE UID=%" PRIu64 ";", lastTimeMod, uid._uid);
    if (!db::exec (ctx.db, s))
    {
        logger::err ("asset2::res_update(%" PRIu64 ") => error updating table\n",  uid._uid);
        return false;
    }

    return true;
}

//********************************************************** 
bool asset2::res_exists (DBContext &ctx, eResType resType, const char *absFilenameIN, UID *out_CAN_BE_NULL_resourceUID, u64 *out_CAN_BE_NULL_lastTimeMod)
{
    if (!ctx.is_valid())
    {
        logger::err ("asset2::res_exists(\"%s\") => invalid ctx\n", absFilenameIN);
        return false;
    }

    db::RST rst;
    char s[256];
    
    sprintf_s (s, sizeof(s), "SELECT UID,lastTimeMod FROM " GOS_ASSET2__TABLE_RES " WHERE type=%d AND abspath='%s'", static_cast<u8>(resType), absFilenameIN);
    if (!db::query (ctx.db, s, &rst)) return false;
    if (rst.fetchRow())
    {
        if (NULL != out_CAN_BE_NULL_resourceUID)	out_CAN_BE_NULL_resourceUID->_uid = rst.getValAsU64(0);
		if (NULL != out_CAN_BE_NULL_lastTimeMod)	*out_CAN_BE_NULL_lastTimeMod = rst.getValAsU64(1);
        return true;
    }

    return false;
}

//********************************************************** 
bool asset2::res_get_info (DBContext &ctx, UID uid, char *out_CAN_BE_NULL_abspath, u32 sizeof_outabspath, eResType *out_CAN_BE_NULL_resType, u64 *out_CAN_BE_NULL_lastTimeMod)
{
    assert (uid.isAResource());

    if (!ctx.is_valid())
    {
        logger::err ("asset2::res_get_info(%" PRIu64 ") => invalid ctx\n",  uid._uid);
        return false;
    }

    db::RST rst;
    char s[128];
    
    sprintf_s (s, sizeof(s), "SELECT lastTimeMod,type,abspath FROM " GOS_ASSET2__TABLE_RES " WHERE UID=%" PRIu64 "", uid._uid);
    if (!db::query (ctx.db, s, &rst)) return false;
    if (rst.fetchRow())
    {
        if (NULL != out_CAN_BE_NULL_lastTimeMod)    *out_CAN_BE_NULL_lastTimeMod = rst.getValAsU64(0);
        if (NULL != out_CAN_BE_NULL_resType)        *out_CAN_BE_NULL_resType = static_cast<eResType>(rst.getValAsU8(1));
        if (NULL != out_CAN_BE_NULL_abspath)        sprintf_s (out_CAN_BE_NULL_abspath, sizeof_outabspath, "%s", rst.getVal(2));

        return true;
    }

    return false;
}

//********************************************************** 
bool asset2::res_is_still_in_use (DBContext &ctx, UID uid)
{
    assert (uid.isAResource());

    if (!ctx.is_valid())
    {
        logger::err ("res_is_still_in_use (%" PRIu64 ") => invalid ctx\n",  uid._uid);
        return false;
    }

    db::RST rst;
    char s[256];
    sprintf_s (s, sizeof(s), "SELECT COUNT(UID) as n FROM " GOS_ASSET2__TABLE_DEPENDS " WHERE childUID=%" PRIu64 " ", uid._uid);
    if (!db::query (ctx.db, s, &rst))
    {
        logger::err ("res_is_still_in_use (%" PRIu64 ") => error querying\n",  uid._uid);
        return false;
    }
    rst.fetchRow();
    return (rst.getValAsU64(0) > 0);
}

//********************************************************** 
bool asset2::res_delete (DBContext &ctx, const UID &uid)
{
    assert (uid.isAResource());

    if (!ctx.is_valid())
    {
        logger::err ("res_delete (%" PRIu64 ") => invalid ctx\n",  uid._uid);
        return false;
    }

    char s[256];
    sprintf_s (s, sizeof(s), "DELETE FROM " GOS_ASSET2__TABLE_RES " WHERE UID=%" PRIu64 "", uid._uid);
    db::exec (ctx.db, s);

    sprintf_s (s, sizeof(s), "DELETE FROM " GOS_ASSET2__TABLE_DEPENDS " WHERE UID=%" PRIu64 " or childUID=%" PRIu64 "", uid._uid, uid._uid);
    db::exec (ctx.db, s);

    if (uid.isAResourceOfType(eResType::gosasset_d))
    {
        sprintf_s (s, sizeof(s), "DELETE FROM " GOS_ASSET2__TABLE_ALIAS " WHERE UID_ini=%" PRIu64 "", uid._uid);
        db::exec (ctx.db, s);
    }
    return true;
}



//*******************************************************
bool asset2::alias_insert (DBContext &ctx, UID uid_of_inifile, const char *alias, const char *absPath)
{
    assert (uid_of_inifile.isAResourceOfType(eResType::gosasset_d));
    assert (NULL != alias);
    assert (NULL != absPath);

    if (!ctx.is_valid())
    {
        logger::err ("alias_insert () => invalid ctx\n");
        return false;
    }

    char s[1024];
    sprintf_s (s, sizeof(s), "INSERT INTO " GOS_ASSET2__TABLE_ALIAS " (alias,UID_ini,abspath) VALUES('%s',%" PRIu64 ",'%s');", alias, uid_of_inifile._uid, absPath);
    if (!db::exec (ctx.db, s))
    {
        logger::err ("alias_insert() => error inserting into table\n");
        return false;
    }

    return true;
}

//*******************************************************
bool asset2::alias_get_info (DBContext &ctx, const char *alias, char *out_CAN_BE_NULL_path, u32 sizeof__out_path, UID *out_CAN_BE_NULL_uid_of_inifile)
{
    if (!ctx.is_valid())
    {
        logger::err ("alias_get_info() => invalid ctx\n");
        return false;
    }

    db::RST rst;
    char s[128];
    
    sprintf_s (s, sizeof(s), "SELECT UID_ini,abspath FROM " GOS_ASSET2__TABLE_ALIAS " WHERE alias='%s'", alias);
    if (!db::query (ctx.db, s, &rst)) return false;
    if (rst.fetchRow())
    {
        if (NULL != out_CAN_BE_NULL_uid_of_inifile)         out_CAN_BE_NULL_uid_of_inifile->_uid = rst.getValAsU64(0);
        if (NULL != out_CAN_BE_NULL_path)                   sprintf_s (out_CAN_BE_NULL_path, sizeof__out_path, "%s", rst.getVal(1));
        return true;
    }

    return false;
}



//*******************************************************
bool asset2::asset_insert (DBContext &ctx, eAssetType assType, const char *rtname, UID uid_of_inifile, u32 declared_on_line, UID signatureUID, UID *out_uid)
{
    assert (uid_of_inifile.isAResourceOfType(eResType::gosasset_d));
    assert (signatureUID.isASignature());
    assert (NULL != out_uid);
    assert (NULL != rtname);

    if (!ctx.is_valid())
    {
        logger::err ("asset_insert () => invalid ctx\n");
        return false;
    }

    //rtname deve essere univoco
    char s[1024];
    db::RST rst;
    
    sprintf_s (s, sizeof(s), "SELECT UID_ini,line FROM " GOS_ASSET2__TABLE_ASSET_LIST " WHERE rtname='%s'", rtname);
    if (!db::query (ctx.db, s, &rst)) return false;
    if (rst.fetchRow())
    {
        UID uid_ini;
        uid_ini._uid = rst.getValAsU64(0);
        const u32 line = rst.getValAsU32(1);

        res_get_info (ctx, uid_ini, s, sizeof(s), NULL, NULL);
        logger::err ("asset_insert () => rtname=%s already exists in DB. Prev declaration at %s@%d\n", rtname, s, line);
        return false;
    }

    //calcolo UID dell'asset
    const eAssetType assetType = signatureUID.getSignatureType();
    //sprintf_s (s, sizeof(s), "%02d%" PRIu64 "%" PRIu64 "%04d", (u8)assetType, uid_of_inifile._uid, signatureUID._uid, declared_on_line);
	sprintf_s (s, sizeof(s), "%02d%016" PRIX64 "%s", (u8)assetType, uid_of_inifile._uid, rtname);
    out_uid->_uid = utils::crc32(s);
    out_uid->_uid |= 0x0100000000000000; //lo marco come virtual asset
    out_uid->_uid |=  (((u64)assetType) << 48); //segno l'assettype


    
    sprintf_s (s, sizeof(s), "INSERT INTO " GOS_ASSET2__TABLE_ASSET_LIST " (UID,UID_ini,line,Signature,rtname) VALUES(\
%" PRIu64 ",\
%" PRIu64 ",\
%d,\
%" PRIu64 ",\
'%s'\
)", out_uid->_uid, uid_of_inifile._uid, declared_on_line, signatureUID._uid, rtname);

if (!db::exec (ctx.db, s))
    {
        logger::err ("asset_insert() => error inserting into table\n");
        return false;
    }

    return true;
}

//*******************************************************
bool asset2::asset_get_info (DBContext &ctx, UID uid, UID *out_CAN_BE_NULL_uid_ini, UID *out_CAN_BE_NULL_signatureUID)
{
    assert (uid.isAnAsset());

    if (!ctx.is_valid())
    {
        logger::err ("asset_get_info(%" PRIu64 ") => invalid ctx\n",  uid._uid);
        return false;
    }

    db::RST rst;
    char s[128];
    
    sprintf_s (s, sizeof(s), "SELECT UID_ini,Signature FROM " GOS_ASSET2__TABLE_ASSET_LIST " WHERE UID=%" PRIu64 "", uid._uid);
    if (!db::query (ctx.db, s, &rst)) return false;
    if (rst.fetchRow())
    {
        if (NULL != out_CAN_BE_NULL_uid_ini)                out_CAN_BE_NULL_uid_ini->_uid = rst.getValAsU64(0);
        if (NULL != out_CAN_BE_NULL_signatureUID)     		out_CAN_BE_NULL_signatureUID->_uid = rst.getValAsU64(1);

        return true;
    }

    return false;
}

//*******************************************************
bool asset2::asset_delete (DBContext &ctx, const UID &uid)
{
    assert (uid.isAnAsset());

    if (!ctx.is_valid())
    {
        logger::err ("asset_delete (%" PRIu64 ") => invalid ctx\n",  uid._uid);
        return false;
    }

    char s[256];
    sprintf_s (s, sizeof(s), "DELETE FROM " GOS_ASSET2__TABLE_ASSET_LIST " WHERE UID=%" PRIu64 "", uid._uid);
    db::exec (ctx.db, s);

    sprintf_s (s, sizeof(s), "DELETE FROM " GOS_ASSET2__TABLE_DEPENDS " WHERE UID=%" PRIu64 " or childUID=%" PRIu64 " ", uid._uid, uid._uid);
    db::exec (ctx.db, s);

    return true;
}


//*******************************************************
bool asset2::asset_rtname_exists (DBContext &ctx, const char *rtname, UID *out__assetUID, UID *out_CAN_BE_NULL_uid_of_inifile, UID *out_CAN_BE_NULL_signatureUID)
{
    assert (NULL != out__assetUID);

    if (!ctx.is_valid())
    {
        logger::err ("asset_rtname_exists() => invalid ctx\n");
        return false;
    }

    db::RST rst;
    char s[128];
    
    sprintf_s (s, sizeof(s), "SELECT UID,UID_ini,Signature FROM " GOS_ASSET2__TABLE_ASSET_LIST " WHERE rtname='%s'", rtname);
    if (!db::query (ctx.db, s, &rst)) return false;
    if (!rst.fetchRow()) return false;

    out__assetUID->_uid = rst.getValAsU64(0);

	if (NULL != out_CAN_BE_NULL_uid_of_inifile)
		out_CAN_BE_NULL_uid_of_inifile->_uid = rst.getValAsU64(1);
	if (NULL != out_CAN_BE_NULL_signatureUID)
		out_CAN_BE_NULL_signatureUID->_uid = rst.getValAsU64(2);
    return true;
}





//*******************************************************
void asset2::signature_manufacture_fullFilename (const DBContext &ctx, UID signatureUID, char *out, u32 sizeof_out)
{
    sprintf_s (out, sizeof_out, "%s/%016" PRIX64 ".gosasset", ctx.folder_assets_bin, signatureUID._uid);
}

//*******************************************************
bool asset2::signature_createUID (eAssetType assTypeIN, const void *buffer, u32 sizeof_buffer, UID *out)
{
    assert (out != NULL);

    if (NULL == out || NULL == buffer || sizeof_buffer < 4)
    {
        out->_uid = 0;
        return false;
    }

    const u32 sizeof_blob = 8+ sizeof_buffer;
    u8 *blob = GOSALLOC_SCRAPT(u8*, sizeof_blob);
    blob[0] = static_cast<u8>(assTypeIN);
    blob[1] = 0;
    blob[2] = 0;
    blob[3] = 0;
    blob[4] = 0;
    blob[5] = 0;
    blob[6] = 0;
    blob[7] = 0;
    memcpy (&blob[8], buffer, sizeof_buffer);

    //crc del blob
    out->_uid = utils::crc32(blob, sizeof_blob);

    //uso il penultimo byte MSB per metterci l'assType
    u64 uu = static_cast<u64>(assTypeIN);
    uu <<= 48;
    out->_uid |= uu;

    GOSFREE_SCRAP(blob);
    return true;
}

//*******************************************************
bool asset2::signature_exists (DBContext &ctx, UID signatureUID)
{
    assert (signatureUID.isASignature());

    if (!ctx.is_valid())
    {
        logger::err ("signature_exists (%" PRIu64 ") => invalid ctx\n",  signatureUID._uid);
        return 0;
    }

    db::RST rst;
    char s[128];
    sprintf_s (s, sizeof(s), "SELECT Signature FROM " GOS_ASSET2__TABLE_SIGNATURE " WHERE Signature=%" PRIu64 "", signatureUID._uid);
    if (!db::query (ctx.db, s, &rst))
    {
        logger::err ("signature_exists (%" PRIu64 ") => error querying\n",  signatureUID._uid);
        return false;
    }

    return rst.fetchRow();
}

//*******************************************************
bool asset2::signature_insert (DBContext &ctx, UID signatureUID)
{
    assert (signatureUID.isASignature());

    if (!ctx.is_valid())
    {
        logger::err ("signature_insert (%" PRIu64 ") => invalid ctx\n",  signatureUID._uid);
        return false;
    }

    gos::DateTime dt;
    dt.setNow_UTC();
    const u64 lastTimeBuilt = dt.getAsNiceU64();

    db::RST rst;
    char s[256];
    sprintf_s (s, sizeof(s), "INSERT INTO " GOS_ASSET2__TABLE_SIGNATURE " (Signature,lastTimeBuilt) VALUES(%" PRIu64 ",%" PRIu64 ")", signatureUID._uid, lastTimeBuilt);
    if (!db::exec (ctx.db, s))
    {
        logger::err ("signature_insert(%" PRIu64 ") => error inserting into table\n", signatureUID._uid);
        return false;
    }

    return true;
}

//********************************************************** 
bool asset2::signature_is_still_in_use (DBContext &ctx, UID signatureUID)
{
    assert (signatureUID.isASignature());

    if (!ctx.is_valid())
    {
        logger::err ("signature_is_still_in_use (%" PRIu64 ") => invalid ctx\n",  signatureUID._uid);
        return false;
    }

    db::RST rst;
    char s[256];
    sprintf_s (s, sizeof(s), "SELECT COUNT(UID) as n FROM " GOS_ASSET2__TABLE_ASSET_LIST " WHERE Signature=%" PRIu64 " ", signatureUID._uid);
    if (!db::query (ctx.db, s, &rst))
    {
        logger::err ("signature_is_still_in_use (%" PRIu64 ") => error querying\n",  signatureUID._uid);
        return false;
    }
    rst.fetchRow();
    return (rst.getValAsU64(0) > 0);
}

//********************************************************** 
bool asset2::signature_delete (DBContext &ctx, UID signatureUID)
{
    assert (signatureUID.isASignature());

    if (!ctx.is_valid())
    {
        logger::err ("signature_delete (%" PRIu64 ") => invalid ctx\n",  signatureUID._uid);
        return false;
    }

    char s[256];
    sprintf_s (s, sizeof(s), "DELETE FROM " GOS_ASSET2__TABLE_SIGNATURE " WHERE Signature=%" PRIu64 "", signatureUID._uid);
    db::exec (ctx.db, s);

    sprintf_s (s, sizeof(s), "DELETE FROM " GOS_ASSET2__TABLE_DEPENDS " WHERE UID=%" PRIu64 " or childUID=%" PRIu64 "", signatureUID._uid, signatureUID._uid);
    db::exec (ctx.db, s);

    signature_manufacture_fullFilename (ctx, signatureUID, s, sizeof(s));
    fs::file_delete(s);
	

    //gli shader sono buildati anche con la versione "d" e ".reflect"
	char s2[512];
    if (signatureUID.isASignatureOfType(eAssetType::vtx_shader) || signatureUID.isASignatureOfType(eAssetType::pxl_shader))
    {
        sprintf_s (s2, sizeof(s2), "%sd", s);	
		fs::file_delete(s2);

        sprintf_s (s2, sizeof(s2), "%s.reflect", s);	
		fs::file_delete(s2);
	}

    if (signatureUID.isASignatureOfType(eAssetType::model3d))
    {
        sprintf_s (s2, sizeof(s2), "%s.model_info.txt", s);
		fs::file_delete(s2);
	}	
    return true;
}


//*******************************************************
bool asset2::signature_getBy_rtname (DBContext &ctx, const char *rtname, UID *out__signatureUID)
{
    assert (NULL != out__signatureUID);

    if (!ctx.is_valid())
    {
        logger::err ("signature_getBy_rtname (%s) => invalid ctx\n", rtname);
        return false;
    }

    db::RST rst;
    char s[256];
    sprintf_s (s, sizeof(s), "SELECT Signature FROM " GOS_ASSET2__TABLE_ASSET_LIST " WHERE rtname='%s'", rtname);
    if (!db::query (ctx.db, s, &rst))
    {
        logger::err ("signature_getBy_rtname (%s) => error querying\n", rtname);
        return false;
    }
    if (rst.fetchRow())
    {
        out__signatureUID->_uid = rst.getValAsU64(0);
        return true;
    }

    out__signatureUID->set_invalid();
    return false;
}

//********************************************************** 
bool asset2::dependency_get_requireBy_list (DBContext &ctx, const asset2::UID &uid, bool bClearListOnStart, asset2::UniqueUIDList *out)
{
    assert (NULL != out);

    if (bClearListOnStart)
        out->reset();

    if (!ctx.is_valid())
    {
        logger::err ("dependency_get_requireBy_list (%" PRIu64 ") => invalid ctx\n",  uid._uid);
        return false;
    }

    db::RST rst;
    char s[256];
    sprintf_s (s, sizeof(s), "SELECT UID FROM " GOS_ASSET2__TABLE_DEPENDS " WHERE childUID=%" PRIu64 "", uid._uid);
    if (!db::query (ctx.db, s, &rst))
    {
        logger::err ("dependency_get_requireBy_list (%" PRIu64 ") => error querying\n",  uid._uid);
        return false;
    }

    while (rst.fetchRow())
    {
        UID childUID;
        childUID._uid = rst.getValAsU64(0);
        out->insert_if_not_exists (childUID);

        if (!dependency_get_requireBy_list (ctx, childUID, false, out))
            return false;
    }
    return true;
}

//********************************************************** 
bool asset2::dependency_exists (DBContext &ctx, UID father, UID child)
{
    assert (father.is_valid());
    assert (child.is_valid());

    if (!ctx.is_valid())
    {
        logger::err ("asset2::dependency_exists(%" PRIu64 ",%" PRIu64 ") => invalid ctx\n", father._uid, child._uid);
        return false;
    }

    db::RST rst;
    char s[128];
    sprintf_s (s, sizeof(s), "SELECT UID FROM " GOS_ASSET2__TABLE_DEPENDS " WHERE UID=%" PRIu64 " AND childUID=%" PRIu64 ";", father._uid, child._uid);
    if (!db::query (ctx.db, s, &rst))
    {
        logger::err ("dependency_exists (%" PRIu64 ",%" PRIu64 ") => error querying\n", father._uid, child._uid);
        return false;
    }

    return rst.fetchRow();

}

//********************************************************** 
bool asset2::dependency_add (DBContext &ctx, UID father, UID child)
{
    assert (father.is_valid());
    assert (child.is_valid());

    if (!ctx.is_valid())
    {
        logger::err ("asset2::dependency_add(%" PRIu64 ",%" PRIu64 ") => invalid ctx\n", father._uid, child._uid);
        return false;
    }

    char s[128];
    sprintf_s (s, sizeof(s), "INSERT INTO " GOS_ASSET2__TABLE_DEPENDS " (UID,childUID) VALUES(%" PRIu64 ",%" PRIu64 ");", father._uid, child._uid);
    return db::exec (ctx.db, s);
}

//********************************************************** 
bool asset2::dependency_add_if_not_exists (DBContext &ctx, UID father, UID child)
{
    if (dependency_exists(ctx, father, child))
		return true;

	return dependency_add (ctx, father, child);
}