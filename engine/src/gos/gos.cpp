#include "gos.h"
#include "logger/gosLogger.h"
#include "gosUtils.h"
#include "gosThreadMsgQ.h"
#include "gosBufferLinear.h"

struct sGOSGlobals
{
	u64						timeStarted_usec;
	gos::Logger				*logger;
	char					*appName;
	char					*pathToWritableFolder;
	u32 					lengthOfAppPathConSlash;
	u32 					lengthOfPathToWritableFolder;
	gos::MultiThreadErrHandler	*errHandler;
};

static sGOSGlobals		gosGlobals;
static gos::Random		gosGlobalsRnd;



//******************************************
bool gos::init (const gos::sGOSInit &init, const char *appName)
{
	char s[1024];

	//assert sulla dimensione dei datatype
	assert (sizeof(i8) == 1);
	assert (sizeof(i16) == 2);
	assert (sizeof(i32) == 4);
	assert (sizeof(i64) == 8);

	assert (sizeof(u8) == 1);
	assert (sizeof(u16) == 2);
	assert (sizeof(u32) == 4);
	assert (sizeof(u64) == 8);

	assert (sizeof(f32) == 4);
	assert (sizeof(f64) == 8);

	memset (&gosGlobals, 0, sizeof(gosGlobals));

	if (!platform::internal_init())
		return false;

	gosGlobals.timeStarted_usec = platform::getTimeNow_usec();

	//console stuff
	if (!console::priv_init())
		return false;

	//memory	
	if (!mem::priv_init(init))
		return false;

	//fs
	if (!fs::priv_init())
		return false;
	

	//determino il path alla writable folder
	switch (init._writableFolder.mode)
	{
	case gos::sGOSInit::eWritableFolder::inTheAppFolder:
		if (0x00 == init._writableFolder.suffix[0] )
			gos::string::utf8::spf (s, sizeof(s), "%s/writable", platform::get_app_path());
		else
			gos::string::utf8::spf (s, sizeof(s), "%s/writable%s", platform::get_app_path(), init._writableFolder.suffix);
		break;

	case gos::sGOSInit::eWritableFolder::inUserFolder:
		if (0x00 == init._writableFolder.suffix[0] )
			gos::string::utf8::spf (s, sizeof(s), "%s/%s/writable", platform::getPhysicalPathToUserFolder(), appName);
		else
			gos::string::utf8::spf (s, sizeof(s), "%s/%s/writable%s", platform::getPhysicalPathToUserFolder(), appName, init._writableFolder.suffix);
		break;
	}
	gos::fs::path_sanitize_in_place(s);
	gosGlobals.pathToWritableFolder = gos::string::utf8::allocStr (gos::get_sys_heap_allocator(), s);
	gos::fs::folder_create (gosGlobals.pathToWritableFolder);
	gos::fs::add_alias ("@w", gosGlobals.pathToWritableFolder, eAliasPathMode::absolutePath, false);


	gosGlobals.lengthOfAppPathConSlash = gos::string::utf8::length_in_byte (gos::get_app_path());
	gosGlobals.lengthOfPathToWritableFolder = gos::string::utf8::length_in_byte (gosGlobals.pathToWritableFolder);

	//global error logger
	gosGlobals.errHandler = new	gos::MultiThreadErrHandler();

	//logger
	switch (init._logMode)
	{
	default:
	case gos::sGOSInit::eLogMode::none:
		gosGlobals.logger = new gos::LoggerNull();
		break;

	case gos::sGOSInit::eLogMode::only_console:
		gosGlobals.logger = new gos::LoggerStdout();
		break;

	case gos::sGOSInit::eLogMode::only_file:
		{
			LoggerStdout *logger = new gos::LoggerStdout();
			logger->disableStdouLogging();
			string::utf8::spf (s, sizeof(s), "%s/log", gos::get_physical_path_to_writable_folder());
			logger->enableFileLogging (s);
			gosGlobals.logger = logger;
		}
		break;

	case gos::sGOSInit::eLogMode::both_console_and_file:
		{
			LoggerStdout *logger = new gos::LoggerStdout();
			string::utf8::spf (s, sizeof(s), "%s/log", gos::get_physical_path_to_writable_folder());
			logger->enableFileLogging (s);
			gosGlobals.logger = logger;
		}
		break;
	}

	gosGlobals.logger->set_visible_level (init._min_visible_log_level);
	gos::logger::log_3 (eTextColor::white, "%s is starting...\n", appName);

	gosGlobals.appName = reinterpret_cast<char*>(gos::string::utf8::allocStr (gos::get_sys_heap_allocator(), appName));


	//generatore random
	{
		u16 y, m, d;
		u8 hh, mm, ss;
		gos::Date::getDateNow(&y, &m, &d);
		gos::Time24::getTimeNow_local(&hh, &mm, &ss);
        const u32 seed = (y * 365 + m * 31 + d) * 24 * 3600 + hh * 3600 + mm * 60 + ss +static_cast<u32>(gosGlobals.timeStarted_usec);
		gosGlobalsRnd.seed(seed);
	}

	if (!gos::thread::internal_init())
		return false;

	return true;
}

//******************************************
void gos::deinit()
{
	gos::Logger *logger = gosGlobals.logger;
	if (NULL != logger)
		logger->log_wl (3, eTextColor::white, "\n\ngos is shutting down...\n");

	delete gosGlobals.errHandler;
	gosGlobals.errHandler = NULL;

	thread::internal_deinit();
	GOSFREE(gos::get_sys_heap_allocator(), gosGlobals.appName);
	GOSFREE(gos::get_sys_heap_allocator(), gosGlobals.pathToWritableFolder);

	console::priv_deinit();
	fs::priv_deinit();
	mem::priv_deinit();
	platform::internal_deinit();

	if (NULL != logger)
	{
		logger->log_wl (3, "FIN\n\n\n\n");
		delete logger;
	}
}

//******************************************
const char* gos::get_app_name()						{ return gosGlobals.appName; }
const char* gos::get_physical_path_to_writable_folder()	{ return gosGlobals.pathToWritableFolder; }
u64 gos::get_time_since_start_msec()					{ return (platform::getTimeNow_usec() - gosGlobals.timeStarted_usec) / 1000; }
u64 gos::get_time_since_start_usec()					{ return platform::getTimeNow_usec() - gosGlobals.timeStarted_usec; }
f32 gos::random01()									{ return gosGlobalsRnd.get01(); }
u32 gos::randomU32(u32 iMax)						{ return gosGlobalsRnd.getU32(iMax); }
f32 gos::random (f32 vMin, f32 vMax)				{ const f32 t = gosGlobalsRnd.get01(); return vMin + (vMax-vMin) * t; }

//******************************************
gos::Logger* gos::logger::get_system_logger()																{ return gosGlobals.logger; }
void gos::logger::inc_indent()																			{ gosGlobals.logger->inc_indent(); }
void gos::logger::dec_indent()																			{ gosGlobals.logger->dec_indent(); }

void gos::logger::log (const char *format, ...)															{ va_list argptr; va_start (argptr, format); gosGlobals.logger->vlog (Logger::LEVEL__DEFAULT, format, argptr); va_end (argptr); }
void gos::logger::log (const eTextColor col, const char *format, ...)                                   { va_list argptr; va_start (argptr, format); gosGlobals.logger->vlog (Logger::LEVEL__DEFAULT, col, format, argptr); va_end (argptr); }

void gos::logger::log_0 (const char *format, ...)														{ va_list argptr; va_start (argptr, format); gosGlobals.logger->vlog (0, format, argptr); va_end (argptr); }
void gos::logger::log_0 (const eTextColor col, const char *format, ...)                             	{ va_list argptr; va_start (argptr, format); gosGlobals.logger->vlog (0, col, format, argptr); va_end (argptr); }

void gos::logger::log_1 (const char *format, ...)														{ va_list argptr; va_start (argptr, format); gosGlobals.logger->vlog (1, format, argptr); va_end (argptr); }
void gos::logger::log_1 (const eTextColor col, const char *format, ...)                             	{ va_list argptr; va_start (argptr, format); gosGlobals.logger->vlog (1, col, format, argptr); va_end (argptr); }

void gos::logger::log_3 (const char *format, ...)														{ va_list argptr; va_start (argptr, format); gosGlobals.logger->vlog (3, format, argptr); va_end (argptr); }
void gos::logger::log_3 (const eTextColor col, const char *format, ...)                             	{ va_list argptr; va_start (argptr, format); gosGlobals.logger->vlog (3, col, format, argptr); va_end (argptr); }

void gos::logger::log_7 (const char *format, ...)														{ va_list argptr; va_start (argptr, format); gosGlobals.logger->vlog (7, format, argptr); va_end (argptr); }
void gos::logger::log_7 (const eTextColor col, const char *format, ...)                             	{ va_list argptr; va_start (argptr, format); gosGlobals.logger->vlog (7, col, format, argptr); va_end (argptr); }

void gos::logger::log_with_prefix (u8 level, const char *prefix, const char *format, ...)                           { va_list argptr; va_start (argptr, format); gosGlobals.logger->vlog_with_prefix (level, prefix, format, argptr); va_end (argptr); }
void gos::logger::log_with_prefix (u8 level, const eTextColor col, const char *prefix, const char *format, ...)     { va_list argptr; va_start (argptr, format); gosGlobals.logger->vlog_with_prefix (level, col, prefix, format, argptr); va_end (argptr); }
void gos::logger::verbose (const char *format, ...)														{ va_list argptr; va_start (argptr, format); gosGlobals.logger->vlog_with_prefix (Logger::LEVEL__VERBOSE, eTextColor::darkYellow, "VERBOSE=>", format, argptr); va_end (argptr); }
void gos::logger::warn (const char *format, ...)														{ va_list argptr; va_start (argptr, format); gosGlobals.logger->vlog_with_prefix (Logger::LEVEL__WARN, eTextColor::magenta, "WARNING=>", format, argptr); va_end (argptr); }
void gos::logger::err (const char *format, ...)
{
	va_list argptr; 
	va_start (argptr, format); 
	gosGlobals.logger->vlog_with_prefix (Logger::LEVEL__ERR, eTextColor::red, "ERROR=> ", format, argptr);
	va_end (argptr);

	//aggiungo l'errore sul globalErr
	va_start (argptr, format); 
	gosGlobals.errHandler->vadd (gos::thread::get_current_threadID(), format, argptr);
	va_end (argptr);

	DBGBREAK;
}

//***************************************************
bool gos::netaddr::get_MAC_address_as_string (const gos::MacAddress &mac, char *out_macAddress, u32 sizeOfMacAddress, char optionalSeparator)
{
	assert (NULL != out_macAddress);
	if (0x00 == optionalSeparator)
	{
		if (sizeOfMacAddress < 13)
		{
			out_macAddress[0] = 0;
			return false;
		}
		sprintf_s (out_macAddress, sizeOfMacAddress, "%02X%02X%02X%02X%02X%02X", mac.b[0], mac.b[1], mac.b[2], mac.b[3], mac.b[4], mac.b[5]);
	}
	else
	{
		if (sizeOfMacAddress < 18)
		{
			out_macAddress[0] = 0;
			return false;
		}
		sprintf_s (out_macAddress, sizeOfMacAddress, "%02X%c%02X%c%02X%c%02X%c%02X%c%02X", mac.b[0], optionalSeparator, 
			mac.b[1], optionalSeparator, 
			mac.b[2], optionalSeparator, 
			mac.b[3], optionalSeparator, 
			mac.b[4], optionalSeparator
			, mac.b[5]);
	}
	return true;
}

//***************************************************
i8 gos::netaddr::compare (const gos::MacAddress &m1, const gos::MacAddress &m2)
{
	for (u8 i = 0; i < 6; i++)
	{
		if (m1.b[i] < m2.b[i])
			return -1;
		if (m1.b[i] > m2.b[i])
			return 1;
	}
	return 0;
}

//***************************************************
void gos::netaddr::ipstr_to_IPv4  (const char *ip, gos::IPv4 *out)
{
	assert (NULL != out);
	memset (out->ips, 0, 4);

	gos::string::utf8::Iter iter;
    iter.setup (ip);

	const UTF8Char chPunto(".");
	i32 n = 0;
	if (string::utf8::extractI32 (iter, &n, &chPunto, 1))
	{
        out->ips[0] = static_cast<u8>(n);
		iter.advanceOneChar();
		if (string::utf8::extractI32 (iter, &n, &chPunto, 1))
		{
            out->ips[1] = static_cast<u8>(n);
			iter.advanceOneChar();
			if (string::utf8::extractI32 (iter, &n, &chPunto, 1))
			{
                out->ips[2] = static_cast<u8>(n);
				iter.advanceOneChar();
				if (string::utf8::extractI32 (iter, &n, &chPunto, 1))
                    out->ips[3] = static_cast<u8>(n);
			}
		}
	}
}

//***************************************************
void gos::netaddr::set_invalid (gos::MacAddress &me)															{ memset(me.b, 0, 6); }
bool gos::netaddr::is_invalid (const gos::MacAddress &me)													{ return (me.b[0]==0 && me.b[1]==0 && me.b[2]==0 && me.b[3]==0 && me.b[4]==0 && me.b[5]==0); }
bool gos::netaddr::is_valid (const gos::MacAddress &me)														{ return !netaddr::is_invalid(me); }
bool gos::netaddr::set_from_MAC_string (gos::MacAddress &me, const char *macString, bool bStringHasSeparator)
{
	if (NULL == macString)
	{
		DBGBREAK;
		netaddr::set_invalid(me);
		return false;
	}

	const size_t len = strlen(macString);
	u8 step = 0;
	if (bStringHasSeparator)
	{
		if (len >= 17)
			step = 3;
	}
	else
	{
		if (len >= 12)
			step = 2;
	}

	if (0 == step)
	{
		//verifica [len], non e' valida!
		DBGBREAK;
		netaddr::set_invalid(me);
		return false;
	}

	char hex[3];
	hex[2] = 0x00;

	u32 ct = 0;
	for (u8 i = 0; i < 6; i++)
	{
		hex[0] = macString[ct];
		hex[1] = macString[ct + 1];
		u32 num;
		if (!gos::string::ansi::hexToInt (hex, &num, 2))
		{
			DBGBREAK;
			netaddr::set_invalid(me);
			return false;
		}
		me.b[i] = static_cast<u8>(num);
		ct += step;
	}
	return true;
}
bool gos::MacAddress::operator== (const gos::MacAddress &z) const											{ return gos::netaddr::compare (*this, z) == 0; }
bool gos::MacAddress::operator!= (const gos::MacAddress &z) const											{ return gos::netaddr::compare (*this, z) != 0; }

//***************************************************
void gos::netaddr::set_invalid (gos::NetAddr &me)											{ set_port(me, 0); }
bool gos::netaddr::is_invalid (const gos::NetAddr &me)										{ return (get_port(me) == 0); }
bool gos::netaddr::is_valid (const gos::NetAddr &me)											{ return !netaddr::is_invalid(me); }
void gos::netaddr::set_from_sockaddr(gos::NetAddr &me, const sockaddr_in &addrIN)				{ memcpy(&me.addr, &addrIN, sizeof(sockaddr_in)); }
void gos::netaddr::set_from_addr(gos::NetAddr &me, const gos::NetAddr &addrIN)				{ memcpy(&me.addr, &addrIN.addr, sizeof(sockaddr_in)); }
void gos::netaddr::set_IPv4(gos::NetAddr &me, const char *ip)								{ me.addr.sin_family = AF_INET; inet_pton (AF_INET, ip, &me.addr.sin_addr.s_addr); }
void gos::netaddr::set_port(gos::NetAddr &me, u16 port)										{ me.addr.sin_family = AF_INET; me.addr.sin_port = htons(static_cast<unsigned short>(port)); }
u16 gos::netaddr::get_port (const gos::NetAddr &me)											{ return static_cast<u16>(ntohs(me.addr.sin_port)); }
sockaddr* gos::netaddr::get_sockaddr(const gos::NetAddr &me)									{ return (sockaddr*)(&me.addr); }
int gos::netaddr::get_sockaddr_len(const gos::NetAddr &me)									{ return sizeof(me.addr); }

u8 gos::netaddr::serialize_to_buffer (const gos::NetAddr &me, u8 *dst, u32 sizeof_dst, bool bIncludePort)
{
	if ( (sizeof_dst < 4) || (bIncludePort && sizeof_dst < 6))
	{
		DBGBREAK;
		return 0;
	}

	gos::IPv4 ipv4;
	netaddr::get_IPv4 (me, &ipv4);

	ipv4.serialize_to_buffer (dst, sizeof_dst);
	if (!bIncludePort)
		return 4;
	gos::utils::bufferWriteU16 (&dst[4], netaddr::get_port(me));
	return 6;
}

u8 gos::netaddr::deserialize_from_buffer (gos::NetAddr &me, const u8 *src, u32 sizeof_src, bool bIncludePort)
{
	if ( (sizeof_src < 4) || (bIncludePort && sizeof_src < 6))
	{
		DBGBREAK;
		return 0;
	}

	gos::IPv4 ipv4;
	ipv4.deserialize_from_buffer (src, sizeof_src);
	netaddr::set_IPv4 (me, ipv4);

	if (!bIncludePort)
		return 4;
	netaddr::set_port (me, gos::utils::bufferReadU16 (&src[4]));
	return 6;
}

void gos::netaddr::set_IPv4 (gos::NetAddr &me, const gos::IPv4 &ip)
{
	char s[32];
	sprintf_s (s, sizeof(s), "%d.%d.%d.%d", ip.ips[0], ip.ips[1], ip.ips[2], ip.ips[3]);
	set_IPv4 (me, s);
}

void gos::netaddr::get_IPv4 (const gos::NetAddr &me, gos::IPv4 *out)							{ assert (NULL != out); char s[32]; get_IPv4 (me, s, sizeof(s)); ipstr_to_IPv4 (s, out); }

void gos::netaddr::get_IPv4 (const gos::NetAddr &me, char *out, u32 sizeof_out)
{
	out[0] = 0x00;
	//const char *ip = inet_ntoa(me.addr.sin_addr);

	char ip[32];
	memset (ip, 0, sizeof(ip));
	inet_ntop (AF_INET, &me.addr.sin_addr, ip, sizeof(ip));
	if (ip[0] != 0x00)
		sprintf_s (out, sizeof_out, "%s", ip);
}

bool gos::netaddr::compare(const gos::NetAddr &a, const gos::NetAddr &b)
{
	if (gos::netaddr::get_port(a) != netaddr::get_port(b))
		return false;
	char ipA[32], ipB[32];
	netaddr::get_IPv4(a, ipA, sizeof(ipA));
	netaddr::get_IPv4(b, ipB, sizeof(ipB));
	if (strcasecmp(ipA, ipB) != 0)
		return false;
	return true;
}

//*************************************************** 
eSocketError gos::socket::open_as_TCP_client (Socket *out_sok, const gos::NetAddr &ipAndPort)
{
	char ip[32];
	gos::netaddr::get_IPv4 (ipAndPort, ip, sizeof(ip));
	return open_as_TCP_client(out_sok, ip, gos::netaddr::get_port(ipAndPort));
}

//*************************************************** 
void gos::socket::UDP_send_broadcast(Socket &sok, const u8 *buffer, u32 nByteToSend, const char *ip, int portNumber, const char *subnetMask)
{
	// Abilita il broadcast
	int i = 1;
    setsockopt(sok.osSok.socketID, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<char*>(&i), sizeof(i));

	// Broadcasta il messaggio
	//const unsigned long	host_addr = inet_addr(ip);
	unsigned long	host_addr;
	inet_pton (AF_INET, ip, &host_addr);

	//const unsigned long	net_mask = inet_addr(subnetMask);
	unsigned long	net_mask;
	inet_pton (AF_INET, subnetMask, &net_mask);

	const unsigned long	net_addr = host_addr & net_mask;
	const unsigned long	dir_bcast_addr = net_addr | (~net_mask);

	sockaddr_in		saAddress;
	saAddress.sin_family = AF_INET;
    saAddress.sin_port = static_cast<unsigned short>(htons(static_cast<unsigned short>(portNumber)));
    saAddress.sin_addr.s_addr = static_cast<unsigned int>(dir_bcast_addr);
    sendto(sok.osSok.socketID, reinterpret_cast<const char*>(buffer), nByteToSend, 0, reinterpret_cast<sockaddr*>(&saAddress), sizeof(saAddress));


	// Disabilita il broadcast
	i = 0;
    setsockopt (sok.osSok.socketID, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<char*>(&i), sizeof(i));
}

//*************************************************** 
bool gos::run_shell_script_and_store_result (const char *cmdLine, gos::Allocator *allocator, char **out_result, u32 *out_resultLen)
{
	assert (NULL != out_resultLen);
	assert (NULL != out_result);

	gos::BufferLinear bf;
	bf.setup (allocator, 1024);

	u32 cursor = 0;
	bf.append_str (cmdLine, &cursor);
	bf.append_str (" 2>&1", &cursor); //appendo 2>&1 per fare redirect di stderr su stdout

    FILE *fp = platform::gos_popen (reinterpret_cast<const char*>(bf._get_pointer(0)), "r");
    if (NULL == fp)
	{
		*out_result = NULL;
		*out_resultLen = 0;
		return false;
	}

	cursor = 0;
	char s[1024];
	memset (s, 0, sizeof(s));
	while (fgets(s, sizeof(s), fp) != NULL)
	{
		bf.append_str (s, &cursor);
	}
	platform::gos_pclose(fp);

	if (0 == cursor)
	{
		*out_resultLen = 0;
		*out_result = NULL;
	}
	else
	{
		*out_resultLen = cursor+1;
		*out_result = GOSALLOCT (char*, allocator, cursor+1);
		memcpy (*out_result, bf._get_pointer(0), cursor +1);
	}
	
	return true;
}

//******************************************
void gos::err::clear()
{
	gosGlobals.errHandler->clear (gos::thread::get_current_threadID());
}

//******************************************
void gos::err::add (const char *format, ...)
{
    va_list argptr; 
    va_start (argptr, format); 
	gosGlobals.errHandler->vadd (gos::thread::get_current_threadID(), format, argptr);
    va_end (argptr);     
}

//******************************************
u32 gos::err::any_error()
{
	return gosGlobals.errHandler->getErrCount(gos::thread::get_current_threadID());
}

//******************************************
const char* gos::err::get_err_by_index (u32 i)
{
	return gosGlobals.errHandler->get_err_by_index(gos::thread::get_current_threadID(), i);
}

//******************************************
void gos_err_deleteThisHandlerIfExists (u32 threadID)
{
	return gosGlobals.errHandler->deleteThisHandlerIfExists (threadID);
}