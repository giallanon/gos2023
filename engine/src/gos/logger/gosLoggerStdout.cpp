#include "gosLoggerStdout.h"
#include "../gos.h"


using namespace gos;



bool LoggerStdout_sortFn_ascendente (const u64 &a, const u64 &b)            { return a > b; }
bool LoggerStdout_sortFn_discendente (const u64 &a, const u64 &b)           { return b > a; }



//*************************************************
LoggerStdout::LoggerStdout()
{
    gos::thread::mutex_create(&mutex);

    flag.zero();
    flag.set (FLAG__SHOULD_LOG_TO_STDOUT);
    flag.set (FLAG__USE_HHMMSSMsec);

    indent = 0;
    isANewLine = 1;
    logToFile = NULL;
    priv_buildIndentStr();
}

//*************************************************
LoggerStdout::~LoggerStdout() 
{
    gos::thread::mutex_destroy(mutex);
    disableFileLogging();
}

//*************************************************
void LoggerStdout::enableFileLogging (const char *fullFolderPathAndName, bool bClearFolder)
{
    logToFile = new LogToFile (fullFolderPathAndName, bClearFolder);
}

//*************************************************
void LoggerStdout::disableFileLogging()
{
    if (NULL != logToFile)
    {
        delete logToFile;
        logToFile = NULL;
    }
}

//*************************************************
void LoggerStdout::priv_buildIndentStr()
{
    u32 n = indent*2;
    if (n > MAX_INDENT_CHAR)
        n = MAX_INDENT_CHAR;

    memset (strIndent, ' ', n);
    strIndent[n] = 0;
}

//*************************************************
void LoggerStdout::priv_out (u8 level, const char *what)
{
    if (isANewLine)
    {
        char hhmmss[16];
        if (flag.isBitSet(FLAG__USE_HHMMSSMsec))
            utils::format_time_msec_as_HHMMSSMS (gos::get_time_since_start_msec(), hhmmss, sizeof(hhmmss), ':');
        else
        {
            gos::Time24 dt;
            dt.setNow_local();
            dt.formatAs_HHMMSS (hhmmss, sizeof(hhmmss), ':');
        }       


        if (flag.isBitSet(FLAG__SHOULD_LOG_TO_STDOUT))
            fprintf (stdout, "[%d] %s %s", level, hhmmss, strIndent);

        if (logToFile)
            logToFile->log ("[%d] %s %s", level, hhmmss, strIndent);

        isANewLine = 0;
    }

    if (flag.isBitSet(FLAG__SHOULD_LOG_TO_STDOUT))
    {
        fprintf (stdout, "%s", what);
        fflush(stdout);
    }

    if (logToFile)
        logToFile->log ("%s", what);
}

//*************************************************
void LoggerStdout::inc_indent() 
{ 
    gos::thread::mutex_lock(mutex);
	++indent; 
	priv_buildIndentStr();
	gos::thread::mutex_unlock(mutex);
}

//*************************************************
void LoggerStdout::dec_indent() 
{
	gos::thread::mutex_lock(mutex);
	if (indent) 
		--indent; 
	priv_buildIndentStr();
	gos::thread::mutex_unlock(mutex);
}

//*************************************************
void LoggerStdout::vlog (u8 level, const eTextColor col, const char *format, va_list argptr)
{
    gos::thread::mutex_lock(mutex);
    {
        const eTextColor prevColor = console::set_text_color(col);
        priv_log (level, NULL, format, argptr);
        console::set_text_color(prevColor);
    }
    gos::thread::mutex_unlock(mutex);
}

//*************************************************
void LoggerStdout::vlog (u8 level, const char *format, va_list argptr)
{
    gos::thread::mutex_lock(mutex);
    priv_log (level, NULL, format, argptr);
    gos::thread::mutex_unlock(mutex);
}

//*************************************************
void LoggerStdout::vlog_with_prefix (u8 level, const char *prefix, const char *format, va_list argptr)
{
	gos::thread::mutex_lock(mutex);
    priv_log (level, prefix, format, argptr);
    gos::thread::mutex_unlock(mutex);
}

//*************************************************
void LoggerStdout::vlog_with_prefix (u8 level, const eTextColor col, const char *prefix, const char *format, va_list argptr)
{
    gos::thread::mutex_lock(mutex);
    {
        const eTextColor prevColor = console::set_text_color(col);
        priv_log (level, prefix, format, argptr);
        console::set_text_color(prevColor);
    }
    gos::thread::mutex_unlock(mutex);
}

//*************************************************
void LoggerStdout::priv_log (u8 level, const char *prefix, const char *format, va_list argptr) 
{
	if (!chklvl(level))
		return;
		
    if (NULL == prefix)
        vsnprintf (buffer, INTERNAL_BUFFER_SIZE, format, argptr);
    else
    {
        const size_t n = strlen(prefix);
        memcpy (buffer, prefix, n);
        vsnprintf (&buffer[n], INTERNAL_BUFFER_SIZE - n, format, argptr);
    }

    u32 n = (u32)strlen(buffer);
	if (n == 0)
		return;


	u32 i = 0;
    if (buffer[0] == '\n')
    {
        if (flag.isBitSet(FLAG__SHOULD_LOG_TO_STDOUT))
            fprintf (stdout, "\n");
        
        if (logToFile)
            logToFile->log ("\n");

        isANewLine = 1;
        i++;
    }

    u32 iStart = i;
    while (1)
    {
        if (buffer[i] == '\n')
        {
            buffer[i] = 0;
            if (i-iStart)
                priv_out (level, &buffer[iStart]);
            
            if (flag.isBitSet(FLAG__SHOULD_LOG_TO_STDOUT))
                fprintf (stdout, "\n");
            
            if (logToFile)
                logToFile->log ("\n");

            isANewLine = 1;
            i++;
            iStart = i;
            continue;
        }

        if (buffer[i] == 0x00)
        {
            if (i-iStart)
                priv_out (level, &buffer[iStart]);
            break;
        }

        ++i;
    }
}


/***************************************************************************
 * class LogToFile
 * 
 * 
 * 
 ****************************************************************************/
LoggerStdout::LogToFile::LogToFile(const char *fullFolderPathAndNameIN, bool bClearFolder)
{
    assert (CHECK_SIZE_COUNTER < FLUSH_COUNTER);
    bIsOpen = false;
    filename = NULL;
    checkFileSizeCounter = 0;
    flushCounter = 0;
    fullFolderPathAndName = priv_allocString (fullFolderPathAndNameIN);

    gos::fs::folder_create (fullFolderPathAndName);
	if (bClearFolder)
	{
		//elimina tutti i file dal folder
		fs::folder_delete_all_file_recursively (fullFolderPathAndName, eFolderDeleteMode::doNotDeleteAnyFolder);
	}
	else
	{
		//elimina solo i file vecchi, se necessario
    	priv_clearLogFolder();
	}

    //apro un nuovo file oppure uso l'ultimo gia' esistente
    bool bCreateNew = true;
    gos::FastArray<u64> elenco (gos::get_scrap_allocator(), 20);
    priv_getLogFileList (elenco);
    if (elenco.get_num())
    {
        elenco.bubbleSort(LoggerStdout_sortFn_discendente);

        char s[1024];
        gos::string::utf8::spf (s, sizeof(s), "%s/%" PRIu64 ".goslog", fullFolderPathAndName, elenco(0));
        if (gos::fs::file_length (s) < ((MAX_FILE_SIZE_BYTE * 80) / 100) )
        {
            bCreateNew = false;
            filename = priv_allocString (s);
        }
    }

    //intestazione iniziale
    if (bCreateNew)
        priv_createNewLogFileAndOpenForAppend();    
    else
    {
        priv_openForAppend();    
        priv_logIntestazione();
    }
}

LoggerStdout::LogToFile::~LogToFile()
{ 
    priv_closeAndFlush();

    if (NULL != fullFolderPathAndName)
    {
        free (fullFolderPathAndName);
        fullFolderPathAndName = NULL;

        if (NULL != filename)
        {
            free (filename);
            filename = NULL;
        }
    }    
}

void LoggerStdout::LogToFile::priv_openForAppend ()
{ 
    bIsOpen = gos::fs::file_open_forWA (&f, filename); 
    flushCounter = 0;
    checkFileSizeCounter = 0;
}

char* LoggerStdout::LogToFile::priv_allocString (const char *strIN) const
{
    const u32 len = 1 + gos::string::utf8::length_in_byte (strIN);
    char *ret = (char*)malloc(len);
    memcpy (ret, strIN, len);
    return ret;
}

void LoggerStdout::LogToFile::priv_logIntestazione()
{
    assert (bIsOpen);

    char ymdhms[64];
    gos::DateTime dt;
    dt.setNow_local();
    dt.formatAs_YYYYMMDDHHMMSS (ymdhms, sizeof(ymdhms));

    gos::fs::fpf (f, "\n\n\n\n============================================================================\n");
    gos::fs::fpf (f, "LOG BEGIN @ %s\n", ymdhms);
#ifdef GOS_PLATFORM__LINUX
    gos::fs::fpf (f, "  platform: linux\n");
#endif
#ifdef GOS_PLATFORM__WINDOWS
    gos::fs::fpf (f, "  platform: windows\n");
#endif
#ifdef _DEBUG
    gos::fs::fpf (f, "  version: DEBUG\n");
#else
    gos::fs::fpf (f, "  build: RELEASE\n");
#endif

}

void LoggerStdout::LogToFile::log (const char *format, ...)
{ 
    if (!bIsOpen)
        priv_openForAppend();
    assert (bIsOpen);
    

    va_list argptr; 
    va_start (argptr, format);
    gos::fs::fpf_valist (f, format, argptr);
    va_end (argptr);

    //ogni tot righe di log su file, chiudo e flusho nella speranza che OS scriva davvero su file
    flushCounter++;
    checkFileSizeCounter++;

    //ogni [LOGFILE_CHECK_SIZE_COUNTER] righe di log su file, verifico la dimensione del file
    //Se supera una certa soglia, passo ad usare un nuovo file
    if (checkFileSizeCounter >= CHECK_SIZE_COUNTER)
    {
        checkFileSizeCounter = 0;
        if (gos::fs::file_length (f) >= MAX_FILE_SIZE_BYTE)
        {
            priv_closeAndFlush();
            priv_createNewLogFileAndOpenForAppend();
        }
    }

    if (flushCounter >= FLUSH_COUNTER)
        priv_closeAndFlush();
}

void LoggerStdout::LogToFile::priv_closeAndFlush()
{
    if (!bIsOpen) 
        return;
    bIsOpen = false;
    gos::fs::file_flush(f);
    gos::fs::file_close (f);
}

void LoggerStdout::LogToFile::priv_createNewLogFileAndOpenForAppend()
{
    if (NULL != filename)
    {
        free (filename);
        filename = NULL;
    }

    char yyyymmddhhmmss[64];
    gos::DateTime dt;
    dt.setNow_local();
    dt.formatAs_YYYYMMDDHHMMSS (yyyymmddhhmmss, sizeof(yyyymmddhhmmss), 0x00, 0x00, 0x00);

    char s[1204];
    gos::string::utf8::spf (s, sizeof(s), "%s/%s.goslog", fullFolderPathAndName, yyyymmddhhmmss);

    gos::File f2;
    if (!gos::fs::file_open_forW (&f2, s, true))
    {
        DBGBREAK;
        return;
    }
    gos::fs::file_close(f2);

    filename = priv_allocString (s);

   	priv_clearLogFolder();

    priv_openForAppend();
    priv_logIntestazione();
}

void LoggerStdout::LogToFile::priv_getLogFileList (gos::FastArray<u64> &elenco) const
{
    //elenco dei file di log nella directory
    gos::FileFind ff;
    if (gos::fs::find_first (&ff, fullFolderPathAndName, "*.goslog"))
    {
        //elenco dei file di log nella directory
        char s[1024];
        do
        {
            if (!gos::fs::find_is_directory(ff))
            {
                gos::fs::extract_filename_without_ext (gos::fs::find_get_filename(ff), s, sizeof(s));
                elenco.append (gos::string::utf8::toU64(s));
            }
        } while (gos::fs::find_next(ff));
        gos::fs::find_close(ff);
    }
}

/*************************************************
* controlla il numero di file presenti nella cartella di log
* Se questo numero e' maggiore di una certa soglia, cancella i piu' vecchi
*/
void LoggerStdout::LogToFile::priv_clearLogFolder()
{
    gos::FastArray<u64> elenco (gos::get_scrap_allocator(), 20);
    priv_getLogFileList (elenco);
        

    //se sono troppi, ne butto via un po'
    if (elenco.get_num() > MAX_NUM_LOGFILE_IN_FOLDER)
    {
        //sorto dal piu' piccolo al piu' grande
        elenco.bubbleSort(LoggerStdout_sortFn_ascendente);
        
        //elimino i file
        const u32 numFileToDelete = elenco.get_num() - MAX_NUM_LOGFILE_IN_FOLDER;
        for (u32 i = 0; i < numFileToDelete; i++)
        {
            char s[1024];
            gos::string::utf8::spf (s, sizeof(s), "%s/%" PRIu64 ".goslog", fullFolderPathAndName, elenco(i));
            gos::fs::file_delete(s);
        }
    }

    elenco.unsetup();
}

