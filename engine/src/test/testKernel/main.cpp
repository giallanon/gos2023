#include "gos.h"
#include "gosUtils.h"
#include "TTest.h"


void testGos (Tester &tester);
void testBit  (Tester &tester);
void testMath(Tester &tester);
void testThread (Tester &tester);
void testIniFile (Tester &tester);
void testFreespaceTracker (Tester &tester);
void testDataBlob (Tester &tester);
void testSparseSet (Tester &tester);
void testImages (Tester &tester);

//********************************
#include "protocol/gosProtocolChSocketTCP.h"
#include "protocol/gosProtocolConsole.h"
void testTCP()
{
    //tento la connessione
    gos::Socket sok;
    {
        gos::socket::init (&sok);
        eSocketError err =  gos::socket::open_as_TCP_client (&sok, "127.0.0.1", 3765);
        if (eSocketError::none != err)
        {
            gos::logger::err ("%s\n", gos::utils::enumToString (err));
            return;
        }
    }

    //bindo la socket al channel
    gos::ProtocolChSocketTCP channel(gos::get_sys_heap_allocator(), 1024, 8192);
    channel.bindSocket(sok);

    //handshake
    gos::logger::log ("handshake\n");
    gos::ProtocolConsole protocol (gos::get_sys_heap_allocator(), 1024);
    if (!protocol.handshake_clientSend (&channel, gos::logger::get_system_logger()))
    {
            gos::logger::err ("unable to handshake\n");
            return;
    }
    gos::logger::log (eTextColor::green, "Connected!\n");

    //siamo dentro!
    protocol.write (&channel, (const u8*)"ciao", 4, 2000);
    protocol.close (&channel);
}

//********************************
void runAllTest()
{
    Tester tester;
    {
        testGos (tester);
		testBit (tester);
        testMath(tester);
        testThread (tester);
        testIniFile (tester);
        testFreespaceTracker (tester);
        testDataBlob (tester);
        testSparseSet (tester);
        testImages (tester);
    }
    tester.printReport();
}



//********************************+
int main(int argc, const char **argv)
{
    gos::sGOSInit init;
    init.memory__set_default_for_NON_games();
    //init.writableFolder_set_mode (gos::sGOSInit::eWritableFolder::inUserFolder);
    if (!gos::init (init, "testKernel"))
        return 1;

    //testTCP();
    runAllTest();


    gos::deinit();

#ifdef GOS_PLATFORM__WINDOWS
    printf ("\nPress any key to terminate\n");
    _getch();
#endif

    return 0;
}