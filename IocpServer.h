#pragma once


#define BUFSIZE 1024
 
#define SERVERPORT 2738

typedef struct
{
    SOCKET hClntSock;
    SOCKADDR_IN clntAddr;
} PER_HANDLE_DATA, *LPPER_HANDLE_DATA;
 
typedef struct
{
    OVERLAPPED overlapped;
	bool bSend;
	bool bRecv;
    char buffer[BUFSIZE];
    WSABUF wsaBuf;
} PER_IO_DATA, *LPPER_IO_DATA;

typedef struct
{
    bool *pbClose;
    SOCKET *phServSock;
	std::vector<SOCKET> *phClientSock;
	HANDLE *phCompletionPort;

} ServerSockData, *LPServerSockData;


class CIocpServer
{
public:
	CIocpServer();
	CIocpServer(HWND _hWndParent);
	virtual ~CIocpServer(void);

	int CreateIocpServer();
	static unsigned int __stdcall CompletionThread(LPVOID pComPort);
	void ErrorHandling(char *message);

	static unsigned int __stdcall AcceptThread(LPVOID pComPort);

	static unsigned int __stdcall RecvEventThread(LPVOID pEventData);

	void RevcEventHandling();

	static void LogPostMessage(CString str);

	static void ServerSendPostMessage(CString str);

	void SendData(CString strData);

	SOCKET hServSock;
	bool bServerClose;
	HANDLE hCompletionPort;

	std::vector<SOCKET> hClientSock;

	static WSAEVENT hRecvEvent;// = WSACreateEvent();

	static HWND hWndParent;

};
