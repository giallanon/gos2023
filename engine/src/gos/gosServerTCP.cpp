#include "gosServerTCP.h"
#include "gos.h"
#include "gosString.h"
#include "gosUtils.h"
#include "protocol/gosProtocolChSocketTCP.h"
#include "protocol/gosProtocolConsole.h"
#include "protocol/gosProtocolWebsocket.h"

using namespace gos;

//definisci questa per attivare una serie di log molto verbosi
#define GOS_SERVERCTP__VERBOSE

//****************************************************
ServerTCP::ServerTCP (u8 maxClientAllowed, gos::Allocator *allocatorIN)
{
    logger = &nullLogger;
    allocator = allocatorIN;
	gos::socket::init (&sok);
    clientList.setup (allocator, maxClientAllowed);
}

//****************************************************
ServerTCP::~ServerTCP()
{
    this->close();
    clientList.unsetup();
}

//****************************************************
eSocketError ServerTCP::start (u16 portNumber)
{
    logger->log ("ProtocolServer::start() on port %d... ", portNumber);
    logger->inc_indent();

    eSocketError err = gos::socket::open_as_TCP_server(&sok, portNumber);
    if (err != eSocketError::none)
    {
        logger->log ("FAIL, error code=%d\n", err);
        logger->dec_indent();
        return err;
    }
    logger->log ("OK\n");

    gos::socket::set_read_timeout_msec  (sok, 0);
    gos::socket::set_write_timeout_msec (sok, 10000);

    logger->log ("listen... ");
    if (!gos::socket::listen(sok))
    {
        logger->log ("FAIL\n");
        logger->dec_indent();
        gos::socket::close(sok);
        return eSocketError::errorListening;
    }
    logger->log ("OK\n");


    //aggiungo la socket al gruppo di oggetti in osservazione
    waitableGrp.socket__add (sok, u32MAX);

    //setup dell'handle array
    clientList.reset();
    handleArray.setup (allocator);


    logger->log ("Done!\n");
    logger->dec_indent();
    return eSocketError::none;
}

//****************************************************
void ServerTCP::close()
{
    if (!gos::socket::is_open(sok))
        return;

    logger->log ("ProtocolServer::close()\n");
    logger->inc_indent();

    //free dei client ancora connessi
    logger->log ("free of client list\n");
    while (clientList.get_num())
    {
        HSokServerClient h = clientList(0);
        client_sendClose(h);
    }
    clientList.reset();

    waitableGrp.socket__remove(sok);

    logger->log ("closing socket\n");
    gos::socket::close(sok);

    logger->log ("handleArray.unsetup");
    handleArray.unsetup();

    logger->log ("Done!\n");
    logger->dec_indent();
}


//****************************************************
bool ServerTCP::ext_socket__add_to_wait_list (gos::Socket &sokIN)
{ 
    return waitableGrp.socket__add (sokIN, EVENT_USER_PARAM_IS_EXTERNAL_SOCKET1);
}


/****************************************************
 * wait
 *
 * resta in attesa per un massimo di timeoutMSec e si sveglia quando
 * la socket riceve qualcosa, oppure quando uno qualunque degli oggetti
 * della waitableGrp si sveglia
 */
u8 ServerTCP::wait (u32 timeoutMSec)
{
    nEvents = 0;
    const u8 n = waitableGrp.wait (timeoutMSec);
    if (n == 0)
        return 0;

    //scanno gli eventi perche' non tutti vanno ritornati, ce ne sono alcuni che devo gesire da me
    for (u8 i=0; i<n; i++)
    {
		switch (waitableGrp.event__get_origin(i))
		{
		default:
			break;

        case eWaitEventOrigin::osevent:
			//un gos::Signal e' stato fired(), lo segnalo negli eventi che ritorno
			eventList[nEvents].evtType = ServerTCP::eEventType::signal_fired;
			eventList[nEvents].data.if_event.osEvent = waitableGrp.event__get_signal_handle(i);
			eventList[nEvents++].data.if_event.userParam = waitableGrp.event__get_user_param_as_u32(i);
			break;

        case eWaitEventOrigin::msgQ:
            //una msgQ ha dei dati in arrivo
            eventList[nEvents].evtType = ServerTCP::eEventType::msgQ_has_data_avail;
			eventList[nEvents].data.if_msgQ.hReadAsU32 = waitableGrp.event__get_msgQ_handle(i).hRead.viewAsU32();
			eventList[nEvents++].data.if_msgQ.userParam = waitableGrp.event__get_user_param_as_u32(i);
            break;

		case eWaitEventOrigin::fsWatcher:
			eventList[nEvents].evtType = ServerTCP::eEventType::fsw_has_data_avail;
			eventList[nEvents].data.if_fsw.fsw = waitableGrp.event__get_fsWatcher_handle(i);
			eventList[nEvents++].data.if_fsw.userParam = waitableGrp.event__get_user_param_as_u32(i);
			break;
		

        case eWaitEventOrigin::socket:
			//l'evento e' stato generato da una socket
			if (u32MAX == waitableGrp.event__get_user_param_as_u32(i))
			{
				//se la socket e' quella del server, allora gestiamo l'eventuale incoming connection
				HSokServerClient clientHandle;
				if (priv_checkIncomingConnection (&clientHandle))
				{
					eventList[nEvents].evtType = ServerTCP::eEventType::new_client_connected;
					eventList[nEvents++].data.if_socket.clientHandleAsU32 = clientHandle.handle.viewAsU32();
				}
			}
			else if (EVENT_USER_PARAM_IS_EXTERNAL_SOCKET1 == waitableGrp.event__get_user_param_as_u32(i))
			{
				eventList[nEvents].evtType = ServerTCP::eEventType::ext_socket1_has_data_avail;
				eventList[nEvents++].data.if_externalSok1.sok = waitableGrp.event__get_socket_handle(i);
			}
			else
			{
				//altimenti la socket che si e' svegliata deve essere una dei miei client gia' connessi, segnalo
				//e ritorno l'evento
				const u32 clientHandleAsU32 = waitableGrp.event__get_user_param_as_u32(i);
				eventList[nEvents].evtType = ServerTCP::eEventType::client_has_data_avail;
				eventList[nEvents++].data.if_socket.clientHandleAsU32 = clientHandleAsU32;
			}
			break;
		}
    }

    return nEvents;
}


//****************************************************
void ServerTCP::client_sendClose (const HSokServerClient hClient)
{
    sRecord *r = NULL;
    if (!handleArray.fromHandleToPointer(hClient.handle, &r))
    {
        //l'handle e' invalido!
        return;
    }

	r->protocol->close(r->ch);
    priv_onClientDeath (hClient, r);
}

//****************************************************
void ServerTCP::priv_onClientDeath (HSokServerClient hClient, sRecord *r)
{
#ifdef GOS_SERVERCTP__VERBOSE
	logger->log("ProtocolServer::priv_onClientDeath()\n");
	logger->inc_indent();
	logger->log("client [0x%08X]\n", hClient.handle.viewAsU32());
#endif

	//marco come "ignora" eventuali eventi in lista che sono relativi a questo client
	for (u8 i = 0; i < nEvents; i++)
	{
		const u16 ev = (u16)eventList[i].evtType;
		if (ev >= (u8)eEventType::new_client_connected && ev <= (u8)eEventType::client_max)
		{
			if (eventList[i].data.if_socket.clientHandleAsU32 == hClient.handle.viewAsU32())
				eventList[i].evtType = eEventType::ignore;
		}
	}

#ifdef GOS_SERVERCTP__VERBOSE
	logger->log("removing socket\n");
#endif
	waitableGrp.socket__remove (r->ch->getSocket());

#ifdef GOS_SERVERCTP__VERBOSE
    logger->log("closing channel\n");
#endif
	r->ch->close();

#ifdef GOS_SERVERCTP__VERBOSE
    logger->log("removing from clientlist\n");
#endif
    clientList.findAndRemove(hClient);

#ifdef GOS_SERVERCTP__VERBOSE
    logger->log("deleting protocol\n");
#endif    
    GOSDELETE_AND_NULL(allocator, r->protocol);

#ifdef GOS_SERVERCTP__VERBOSE
    logger->log("deleting channel\n");
#endif    
	GOSDELETE_AND_NULL(allocator, r->ch);

#ifdef GOS_SERVERCTP__VERBOSE
    logger->log("dealloc handle\n");
#endif    
    handleArray.release(hClient.handle);

#ifdef GOS_SERVERCTP__VERBOSE
    logger->dec_indent();
#endif
}

//****************************************************
ServerTCP::eEventType ServerTCP::event__get_type (u8 iEvent) const
{
    assert (iEvent < nEvents);
    return eventList[iEvent].evtType;
}

//****************************************************
u32 ServerTCP::event__get_user_param(u8 iEvent) const
{
	assert(iEvent < nEvents);
	switch (eventList[iEvent].evtType)
	{
    case ServerTCP::eEventType::signal_fired:			return eventList[iEvent].data.if_event.userParam;
	case ServerTCP::eEventType::msgQ_has_data_avail:	return eventList[iEvent].data.if_msgQ.userParam;
	case ServerTCP::eEventType::fsw_has_data_avail:		return eventList[iEvent].data.if_fsw.userParam;
	default:
		DBGBREAK;
		return 0;
	}
}

//****************************************************
gos::Signal ServerTCP::event__get_signal_handle(u8 iEvent) const
{
    assert (iEvent < nEvents);
    assert (eventList[iEvent].evtType == ServerTCP::eEventType::signal_fired);
    return eventList[iEvent].data.if_event.osEvent;
}

//****************************************************
HThreadMsgR ServerTCP::event__get_msgQ_handle(u8 iEvent) const
{
    assert (iEvent < nEvents);
    assert (eventList[iEvent].evtType == ServerTCP::eEventType::msgQ_has_data_avail);

    HThreadMsgR ret;
    ret.hRead.setFromU32 (eventList[iEvent].data.if_msgQ.hReadAsU32);    
    return ret;
}

//****************************************************
gos::Socket ServerTCP::event__get_ext_socket1_handle(u8 iEvent) const
{
    assert (iEvent < nEvents);
    assert (eventList[iEvent].evtType == ServerTCP::eEventType::ext_socket1_has_data_avail);

    return eventList[iEvent].data.if_externalSok1.sok;
}

//****************************************************
gos::FSWatcher* ServerTCP::event__get_fsWather_handle(u8 iEvent) const
{
    assert (iEvent < nEvents);
    assert (eventList[iEvent].evtType == ServerTCP::eEventType::fsw_has_data_avail);
    return eventList[iEvent].data.if_fsw.fsw;
}

//****************************************************
HSokServerClient ServerTCP::event__get_client_handle(u8 iEvent) const
{
    assert (iEvent < nEvents);
    assert ((u8)eventList[iEvent].evtType >= 100);

    HSokServerClient h;
    h.handle.setFromU32 (eventList[iEvent].data.if_socket.clientHandleAsU32);
    return h;
}

//****************************************************
bool ServerTCP::priv_checkIncomingConnection (HSokServerClient *out_clientHandle)
{
#ifdef GOS_SERVERCTP__VERBOSE    
    logger->log ("ProtocolServer::priv_checkIncomingConnection()\n");
    logger->inc_indent();
#endif

    bool ret = priv_checkIncomingConnection2(out_clientHandle);

#ifdef GOS_SERVERCTP__VERBOSE
    logger->dec_indent();
#endif
    return ret;
}
bool ServerTCP::priv_checkIncomingConnection2 (HSokServerClient *out_clientHandle)
{
    gos::Socket acceptedSok;
	if (!gos::socket::accept(sok, &acceptedSok))
    {
        logger->log("ProtocolServer::priv_checkIncomingConnection() => accept failed\n");
		return false;
    }

	ProtocolChSocketTCP	*ch = GOSNEW(allocator, ProtocolChSocketTCP) (allocator, u16MAX, 2*u16MAX);
	ch->bindSocket(acceptedSok);



    //ok, ho un client che si vuole connettere, dovrei ricevere l'handshake
    //attendo un tot in modo da ricevere una comunicazione dalla socket appena connessa.
    //I dati che leggo devono essere un valido handshake per uno dei protocolli supportati
	const u32 nBytesRead = ch->read(5000);

    if (nBytesRead == 0 || nBytesRead >= protocol::RES_ERROR)
    {
        logger->log("ProtocolServer::priv_checkIncomingConnection() => timeout waiting for handshake. Closing connection to the client\n");
		ch->close();
		GOSDELETE_AND_NULL(allocator, ch);
        return false;
    }

	IProtocol *protocol = NULL;
    while (1)
    {
        //Se e' un client websocket, gestiamo il suo handshake
        if (ProtocolWebsocket::server_isAValidHandshake(ch->getReadBuffer(), ch->getNumBytesInReadBuffer()))
        {
#ifdef GOS_SERVERCTP__VERBOSE            
            logger->log ("it's a websocket\n");
#endif            
			protocol = GOSNEW(allocator, ProtocolWebsocket) (allocator, 1024 * 8);
            break;
        }

        //Se e' un client console, abbiamo un semplice handshake
        if (ProtocolConsole::server_isAValidHandshake(ch->getReadBuffer(), ch->getNumBytesInReadBuffer()))
        {
#ifdef GOS_SERVERCTP__VERBOSE            
    logger->log ("it's a console\n");
#endif    
			protocol = GOSNEW(allocator, ProtocolConsole) (allocator, 512);
            break;
        }

        //errore
        logger->log ("ProtocolServer::priv_checkIncomingConnection() => client handsake is invalid, closing connection\n");
		ch->close();
		GOSDELETE_AND_NULL(allocator, ch);
        return false;
    }

	assert(protocol != NULL);

	//provo a portare a termine l'handshake
	if (!protocol->handshake_serverAnswer(ch, logger))
	{
		logger->log("ProtocolServer::priv_checkIncomingConnection() =>  client handsake failed, closing connection\n");
		GOSDELETE_AND_NULL(allocator, protocol);
		ch->close();
		GOSDELETE_AND_NULL(allocator, ch);
		return false;
	}


    //tuttok ok. Genero un handle per il client
    HSokServerClient newClientHandle;
    sRecord *r = handleArray.reserve (&newClientHandle.handle);
    if (NULL == r)
    {
        logger->log ("ProtocolServer::priv_checkIncomingConnection() => connection was accepted but we have no more free handle, closing client socket\n");
		
		protocol->close(ch);
		GOSDELETE_AND_NULL(allocator, protocol);
		
		ch->close();
		GOSDELETE_AND_NULL(allocator, ch);
		return false;
	}
	
    *out_clientHandle = newClientHandle;
	r->protocol = protocol;
	r->ch = ch;

	waitableGrp.socket__add (acceptedSok, newClientHandle.handle.viewAsU32());
    clientList.append (newClientHandle);

#ifdef GOS_SERVERCTP__VERBOSE
    logger->log ("Done!\n");
#endif

    return true;
}

//****************************************************
u32 ServerTCP::client_read (const HSokServerClient hClient, gos::ProtocolBuffer &out_buffer)
{
    sRecord *r = NULL;
    if (!handleArray.fromHandleToPointer(hClient.handle, &r))
    {
        //l'handle e' invalido!
        return 0;
    }

    const u32 ret = r->protocol->read (r->ch, 0, out_buffer);
	if (ret >= protocol::RES_ERROR)
    {
        priv_onClientDeath(hClient, r);
        return u32MAX;
    }
	
    return ret;
}

//****************************************************
u32 ServerTCP::client_writeBuffer (const HSokServerClient hClient, const u8 *bufferIN, u16 nBytesToWrite)
{
    sRecord *r = NULL;
    if (!handleArray.fromHandleToPointer(hClient.handle, &r))
    {
        //l'handle � invalido!
        return 0;
    }
    
	const u32 ret = r->protocol->write (r->ch, bufferIN, nBytesToWrite, 1000);
	if (ret >= protocol::RES_ERROR)
	{
		priv_onClientDeath(hClient, r);
		return u32MAX;
	}

	return ret;
}
