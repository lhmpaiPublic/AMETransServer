#include "StdAfx.h"
#include "IocpServer.h"


WSAEVENT CIocpServer::hRecvEvent = NULL;
HWND CIocpServer::hWndParent=NULL;

CIocpServer::CIocpServer(HWND _hWndParent):
hServSock(0),
hClientSock(0),
bServerClose(false)
{
	hWndParent = _hWndParent;
}

CIocpServer::CIocpServer():
hServSock(0),
hClientSock(0),
bServerClose(false)
{
	hWndParent = NULL;
}

CIocpServer::~CIocpServer()
{
	bServerClose = true;
	closesocket(hServSock);
	WSACleanup();
}

int CIocpServer::CreateIocpServer()
{
    WSADATA wsaData;
    if(WSAStartup(MAKEWORD(2,2), &wsaData) != 0)
        ErrorHandling("WSAStartup() error!");
 
    hCompletionPort = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);
 
	ServerSockData ServerData;
	ServerData.phServSock = &hServSock;
	ServerData.pbClose = &bServerClose;
	ServerData.phCompletionPort = &hCompletionPort;
	ServerData.phClientSock = &hClientSock;

    SYSTEM_INFO SystemInfo;
    GetSystemInfo(&SystemInfo);
    for(int i=0; i<(int)SystemInfo.dwNumberOfProcessors-1; ++i)
        _beginthreadex(NULL, 0, CompletionThread, (LPVOID)&ServerData, 0, NULL);
 
    hServSock = WSASocket(AF_INET, SOCK_STREAM, 0, NULL, 0, WSA_FLAG_OVERLAPPED);
 
    SOCKADDR_IN servAddr;
    servAddr.sin_family = AF_INET;
    servAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    //servAddr.sin_port = htons(atoi("2738"));
    servAddr.sin_port = htons(SERVERPORT);

    bind(hServSock, (SOCKADDR*)&servAddr, sizeof(servAddr));
    listen(hServSock, 5);

	_beginthreadex(NULL, 0, AcceptThread, (LPVOID)&ServerData, 0, NULL);

	hRecvEvent = WSACreateEvent();

	CString strLogMsg = "";
	strLogMsg.Format(_T("%s"), _T("IocpServer Start!!"));
	LogPostMessage(strLogMsg);
    return 0;
}

unsigned int __stdcall CIocpServer::AcceptThread(LPVOID pServerData)
{

	ServerSockData ServerData = *((ServerSockData*)pServerData);

    LPPER_IO_DATA PerIoData;
    LPPER_HANDLE_DATA PerHandleData;
 
    int RecvBytes;
    int Flags;

	CString strLogMsg = "";
	while(*ServerData.pbClose == false)
	{
		SOCKET hClientSock = NULL;

		SOCKADDR_IN clntAddr;
		int addrLen = sizeof(clntAddr);

		hClientSock = accept(*ServerData.phServSock, (SOCKADDR*)&clntAddr, &addrLen);
		(*ServerData.phClientSock).push_back(hClientSock);

		// 접속한 클라이언트 정보 출력
		strLogMsg.Format(_T("[TCP 서버] 클라이언트 접속: IP 주소=%s, 포트 번호=%d"), 
			CString(inet_ntoa(clntAddr.sin_addr)), ntohs(clntAddr.sin_port));
		LogPostMessage(strLogMsg);

		strLogMsg.Format(_T("%s"), _T("Client 접속!!"));
		LogPostMessage(strLogMsg);
 
        PerHandleData = (LPPER_HANDLE_DATA)malloc(sizeof(PER_HANDLE_DATA));
        PerHandleData->hClntSock = hClientSock;
        memcpy(&(PerHandleData->clntAddr), &clntAddr, addrLen);
 
        CreateIoCompletionPort((HANDLE)hClientSock, *ServerData.phCompletionPort, (DWORD)PerHandleData, 0);
 
        PerIoData = (LPPER_IO_DATA)malloc(sizeof(PER_IO_DATA));
        memset(&(PerIoData->overlapped), 0, sizeof(OVERLAPPED));
        PerIoData->wsaBuf.len = BUFSIZE;
        PerIoData->wsaBuf.buf = PerIoData->buffer;
		PerIoData->bRecv = true;
		PerIoData->bSend = false;
        Flags = 0;
 
        WSARecv(PerHandleData->hClntSock, &(PerIoData->wsaBuf), 1, (LPDWORD)&RecvBytes, (LPDWORD)&Flags, &(PerIoData->overlapped), NULL);
 
    }
 
    return 0;
}

unsigned int __stdcall CIocpServer::RecvEventThread(LPVOID pEventData)
{
	CIocpServer *EventData = (CIocpServer*)pEventData;
	EventData->RevcEventHandling();
	return 0;
}

void CIocpServer::RevcEventHandling()
{
	CString strLogMsg = "";
	while(bServerClose == false)
    {
		WSAWaitForMultipleEvents(1, &hRecvEvent, TRUE, WSA_INFINITE, FALSE);  

		strLogMsg.Format(_T("전송된 바이트 수 : "));
		LogPostMessage(strLogMsg);
	}
}

void CIocpServer::SendData(CString strData)
{
	LPPER_IO_DATA PerIoData;
	PerIoData = (LPPER_IO_DATA)malloc(sizeof(PER_IO_DATA));
    memset(&(PerIoData->overlapped), 0, sizeof(OVERLAPPED));

	//WSABUF dataBuf;
    char message[1024] = {0,};
	int sendBytes = 0;

	CStringA strSendData = strData;
	sprintf_s(message, 1024, "%s", strSendData);

	PerIoData->wsaBuf.len = strSendData.GetLength();
	PerIoData->wsaBuf.buf = PerIoData->buffer;
	PerIoData->bRecv = false;
	PerIoData->bSend = true;
	sprintf_s(PerIoData->buffer, 1024, "%s", strSendData);

	for(int i = 0; i <(int) hClientSock.size(); i++)
	{
		if(WSASend(hClientSock[i], &(PerIoData->wsaBuf), 1, (LPDWORD)&sendBytes, 0, &(PerIoData->overlapped), NULL) == SOCKET_ERROR)
		{
			if(WSAGetLastError() != WSA_IO_PENDING)
				ErrorHandling("WSASend() error");
		}
	}
}


unsigned int __stdcall CIocpServer::CompletionThread(LPVOID pComPort)
{
    //HANDLE hCompletionPort = (HANDLE)pComPort;
	ServerSockData ServerData = *((ServerSockData*)pComPort);

    DWORD BytesTransferred;
    LPPER_HANDLE_DATA PerHandleData;
	LPPER_IO_DATA PerIoData;
	DWORD flags;

	CString strLogMsg = "";
	CString strServerSendMsg = "";
	while(1) {
		GetQueuedCompletionStatus( *ServerData.phCompletionPort, &BytesTransferred, (LPDWORD)&PerHandleData, (LPOVERLAPPED*)&PerIoData, INFINITE);

		if(BytesTransferred == 0)
		{
			// 접속한 클라이언트 정보 출력
			strLogMsg = "";
			SOCKADDR_IN clientaddr;
			int addrlen = sizeof(clientaddr);
			getpeername(PerHandleData->hClntSock, (SOCKADDR *)&clientaddr, &addrlen);
			strLogMsg.Format(_T("[TCP 서버] 클라이언트 접속: IP 주소=%s, 포트 번호=%d"), 
				CString(inet_ntoa(clientaddr.sin_addr)), ntohs(clientaddr.sin_port));
			LogPostMessage(strLogMsg);

			strLogMsg.Format(_T("Recv Data : %s"), _T("Client 접속해제!!"));
			LogPostMessage(strLogMsg);

			std::vector<SOCKET>::iterator itSocket = std::find((*ServerData.phClientSock).begin(), (*ServerData.phClientSock).end(), PerHandleData->hClntSock);

			(*ServerData.phClientSock).erase(itSocket);

			closesocket(PerHandleData->hClntSock);
			free(PerHandleData);
			free(PerIoData);
			continue;
		}

		if(PerIoData->bRecv == true)
		{
			PerIoData->wsaBuf.buf[BytesTransferred] = '\0';

			strLogMsg = "";
			strServerSendMsg = "";

			strServerSendMsg.Format(_T("Recv Data : %s"), CString(PerIoData->wsaBuf.buf));

			// 접속한 클라이언트 정보 출력		
			SOCKADDR_IN clientaddr;
			int addrlen = sizeof(clientaddr);
			getpeername(PerHandleData->hClntSock, (SOCKADDR *)&clientaddr, &addrlen);
			strLogMsg.Format(_T("[클라이언트 IP 주소=%s, 포트 번호=%d] %s"), 
				CString(inet_ntoa(clientaddr.sin_addr)), ntohs(clientaddr.sin_port), strServerSendMsg);
			LogPostMessage(strLogMsg);

			//클라이언트로부터 받은 메시지 접속한 클라이언트 모두에게 전송
			ServerSendPostMessage(strServerSendMsg);

			memset(&(PerIoData->overlapped), 0, sizeof(OVERLAPPED));
			PerIoData->wsaBuf.len = BUFSIZE;
			PerIoData->wsaBuf.buf = PerIoData->buffer;

			flags = 0;

			WSARecv(PerHandleData->hClntSock, &(PerIoData->wsaBuf), 1, NULL, &flags, &(PerIoData->overlapped), NULL);
		}
		else if(PerIoData->bSend == true)
		{
			strLogMsg.Format(_T("Send Data : %s"), CString(PerIoData->wsaBuf.buf));
			LogPostMessage(strLogMsg);
		}
    }
 
    return 0;
}
 
void CIocpServer::ErrorHandling(char *message)
{
	CString strLogMsg = "";
	strLogMsg = message;
	LogPostMessage(strLogMsg);

    exit(1);
}

void CIocpServer::LogPostMessage(CString str)
{
	int len = str.GetLength()+1;
	TCHAR* _tbuf = new TCHAR[len];
	ZeroMemory(_tbuf, len);
	_stprintf_s(_tbuf, len, _T("%s"), str.GetBuffer());
	PostMessage(hWndParent, WM_LOGPOSTMSG, 0, (LPARAM)_tbuf);
}

void CIocpServer::ServerSendPostMessage(CString str)
{
	int len = str.GetLength()+1;
	TCHAR* _tbuf = new TCHAR[len];
	ZeroMemory(_tbuf, len);
	_stprintf_s(_tbuf, len, _T("%s"), str.GetBuffer());
	PostMessage(hWndParent, WM_SERVERSENDMSG, 0, (LPARAM)_tbuf);
}