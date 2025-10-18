// MainDlg.cpp : implementation of the CMainDlg class
//
/////////////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "resource.h"

#include "MainDlg.h"
#include "IocpServer.h"
#include "StaticCalculation.h"


BOOL CMainDlg::PreTranslateMessage(MSG* pMsg)
{
	return CWindow::IsDialogMessage(pMsg);
}

BOOL CMainDlg::OnIdle()
{
	UIUpdateChildWindows();
	return FALSE;
}
//char *ecvt( double value, int count, int *dec, int *sign );
//value : 문자열로 변환될 실수 값
//count : 변환할 문자열의 길이
//dec : 소수점의 위치가 저장될 변수의 포인터
//sign : 부호가 저장될 변수의 포인터
//반환값 : 변환된 문자열이 저장된 내부 정적영역 버퍼의 포인터

LRESULT CMainDlg::OnInitDialog(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/)
{
	// center the dialog on the screen
	CenterWindow();

	// set icons
	HICON hIcon = AtlLoadIconImage(IDR_MAINFRAME, LR_DEFAULTCOLOR, ::GetSystemMetrics(SM_CXICON), ::GetSystemMetrics(SM_CYICON));
	SetIcon(hIcon, TRUE);
	HICON hIconSmall = AtlLoadIconImage(IDR_MAINFRAME, LR_DEFAULTCOLOR, ::GetSystemMetrics(SM_CXSMICON), ::GetSystemMetrics(SM_CYSMICON));
	SetIcon(hIconSmall, FALSE);

	// register object for message filtering and idle updates
	CMessageLoop* pLoop = _Module.GetMessageLoop();
	ATLASSERT(pLoop != NULL);
	pLoop->AddMessageFilter(this);
	pLoop->AddIdleHandler(this);

	UIAddChildWindowContainer(m_hWnd);
	
	m_ListBox.Attach(GetDlgItem(IDC_LOGTEXT));

	m_eSendMsg.Attach(GetDlgItem(IDC_SENDMSG));

	server = new CIocpServer(m_hWnd);
	server->CreateIocpServer();

	return TRUE;
}

LRESULT CMainDlg::OnDestroy(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/)
{
	// unregister message filtering and idle updates
	CMessageLoop* pLoop = _Module.GetMessageLoop();
	ATLASSERT(pLoop != NULL);
	pLoop->RemoveMessageFilter(this);
	pLoop->RemoveIdleHandler(this);

	return 0;
}

LRESULT CMainDlg::OnLogPostMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL& /*bHandled*/)
{

	LPTSTR str = (LPTSTR)lParam;
	m_ListBox.AddString(str);
	int icount = m_ListBox.GetCount();
	m_ListBox.SetTopIndex(icount-1);
	delete str;
	return 0;
}

LRESULT CMainDlg::OnOK(WORD /*wNotifyCode*/, WORD wID, HWND /*hWndCtl*/, BOOL& /*bHandled*/)
{
	// TODO: Add validation code 
	CloseDialog(wID);
	return 0;
}

LRESULT CMainDlg::OnCancel(WORD /*wNotifyCode*/, WORD wID, HWND /*hWndCtl*/, BOOL& /*bHandled*/)
{
	CloseDialog(wID);
	return 0;
}

void CMainDlg::CloseDialog(int nVal)
{
	DestroyWindow();
	::PostQuitMessage(nVal);
}

LRESULT CMainDlg::OnClientSendData(WORD /*wNotifyCode*/, WORD wID, HWND /*hWndCtl*/, BOOL& /*bHandled*/)
{
	// TODO: Add validation code 

	CString strSendMsg;

	m_eSendMsg.GetWindowText(strSendMsg);

	if(strSendMsg.IsEmpty())
	{
		m_ListBox.AddString(_T("전송할 Msg가 없습니다"));
		int icount = m_ListBox.GetCount();
		m_ListBox.SetTopIndex(icount-1);
	}
	else
	{

		int len = strSendMsg.GetLength() + 20;
		TCHAR* _tbuf = new TCHAR[len];
		ZeroMemory(_tbuf, len);
		_stprintf_s(_tbuf, len, _T("서버메시지 :=: %s"), strSendMsg);
		server->SendData(_tbuf);
		delete _tbuf;
	}
	return 0;
}

LRESULT CMainDlg::OnServerSendPostMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL& /*bHandled*/)
{

	LPTSTR str = (LPTSTR)lParam;
	m_ListBox.AddString(str);

	server->SendData(str);

	delete str;
	return 0;
}


LRESULT CMainDlg::OnBnClickedTranscoordinate(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/)
{
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	
	//입력
	//도 분 초가 십진수 형태로 표시됨 즉 dms : ddd.mmssssss.... 형식
	//34.410418481  즉 34도 41분 04.18481초가 입력되면
	//계산결과
	//34.6844957796가 됨 34.684495780555551값이여야 함 함수 정확함 계산기로 계산 하여 검증함
	double ddtemp = CStaticCalculation::DMStoDEG(34.410418481);

	short d=0, m=0;
	double s = 0.0;
	//34.6844957796 -> 34.410418480655999 역변환 오차발생 34.684495780555551 -> 34.410418480999994 근사값 나옴
	//함수 정확하게 나옴
	double degtemp = CStaticCalculation::DEGtoDMS(34.684495780555551, d, m, s);


	//입력
	//phi = 35
	//lam = 128
	//h = 35
	//출력
	//x= -3 220 189.956
	//y=  4 121 655.188
	//z=  3 637 886.984   이면 맞음
	double x, y, z;
	CStaticCalculation::WGPtoWCTR(35,128,35,x, y, z, 0);

	double phi, lam, h;
	CStaticCalculation::WCTRtoWGP(x, y, z, phi, lam, h, 0);


	//*********************  
	//  test utm  UTM 변환 test
	//*********************
	//타원의 설정
	//a = AB '    6377397.155
	//f = FB '  1 / 299.152813
	//변환 Datum의 원점 및 scale factor 설정
	//x0 = 0
	//y0 = 500000
	//phi0 = 0
	//lam0 = 129.0
	//ok = 0.9996
	//계산결과  xn = 552 695.592 474
	//yn = 389 152.940 910 이 나오면 됨
	double xn, yn;
	CStaticCalculation::GPtoTM(5.0, 128.0, 6377397.155, 1.0/299.152813, 0, 500000, 0, 129.0, 0.9996, xn, yn);


	//계산결과  phi_1 = 5   (위도)
	//lam_1 = 128 (경도) 가 나오면 됨
	double phi_1, lam_1;
	CStaticCalculation::TMtoGP(xn, yn, 6377397.155, 1.0/299.152813, 0, 500000, 0, 129.0, 0.9996, phi_1, lam_1);

	//**********************  
	//  test tm  한국의 경위도 test
	//**********************
	//타원의 설정
	//a = AB
	//f = FB
	// 변환 Datum의 원점 및 scale factor 설정
	//x0 = 500000
	//y0 = 200000
	//phi0 = 38
	//lam0 = 127.0028902777 ' 경도에 10.405초 가산할 경우
	//lam0# = 127.0              ' 경도에 10.405초 가산않할 경우
	//ok = 1.0
	//계산결과  xn = 167 584.614 424
	//yn = 291 015.047 770 이 나오면 됨
	CStaticCalculation::GPtoTM(35.0, 128.0, 6377397.155, 1.0/299.152813,500000, 200000, 38.0, 127.0028902777, 1.0, xn, yn);

	//계산결과  phi_1 = 35  (위도)
	//lam_1 = 128 (경도) 가 나오면 됨
	CStaticCalculation::TMtoGP(xn, yn, 6377397.155, 1.0/299.152813,500000, 200000, 38.0, 127.0028902777, 1.0, phi_1, lam_1);

	//=========================================================================
	//WGS 경위도를 한국의 경위도로 변경
	//========================================================================
	double phiW = CStaticCalculation::DMStoDEG(34.411562137);	//삼각점 KH21 WGS 위도 34도 41분 15.62137초
	double lamW = CStaticCalculation::DMStoDEG(127.150780101);	//경도 127도 15분 07.80101초
	//mode :  molodensky 변환
	double hW = 183.264;
	//WGS 경위도를 한국의 경위도로 변경
	double phiB = 0;
	double lamB = 0;
	double hB = 0;
	CStaticCalculation::WGPtoBGP(phiW, lamW, hW, true, phiB, lamB, hB);
	phi = CStaticCalculation::DEGtoDMS(phiB,  d, m, s);			//삼각점 KH21 위도 34-41-04.35495 <-계산결과 41.35666초
	lam = CStaticCalculation::DEGtoDMS(lamB,  d, m, s);			//경도 127-15-15.35157 <-계산결과 15.25274초
																//표고  156.46 이면 맞음 <- 계산결과 110.24798(타원체고)
	
	//================================================================
	//역변환 테스트 하여 값 확인
	//34.411562137
	//127.150780101
	//183.264
	//===============================================================
	phiB = CStaticCalculation::DMStoDEG(phi); 
	lamB = CStaticCalculation::DMStoDEG(lam); 
	CStaticCalculation::BGPtoWGP(phiB, lamB, hB, true, phiW, lamW, hW);
	phi = CStaticCalculation::DEGtoDMS(phiW,  d, m, s);
	lam = CStaticCalculation::DEGtoDMS(lamW,  d, m, s);	


	//WGS 경위도를 한국의 직교좌표로 환산
	//izone = 2, dLam = 10.405 ' 경도에 10.405초 가산
	double xb = 0;
	double yb = 0;
	CStaticCalculation::WGPtoKTM(phiW, lamW, hW, 2, 10.405, xb, yb, hB);

	//***************************  
	//	한국의 직교좌표를 WGS84 경위도로 변환
	//***************************
	//xb = 132166.767
	//yb = 223029.96
	//hB = 110.2479
	//izone = 2
	//dLam = 10.405 ' 경도에 10.405초 가산
	CStaticCalculation::KTMtoWGP(132166.767, 223029.96, 110.2479, 2, 10.405, phiW, lamW, hW);
	phi = CStaticCalculation::DEGtoDMS(phiW,  d, m, s);		//삼각점 KH21 WGS 위도 34-41-15.62137
	lam = CStaticCalculation::DEGtoDMS(lamW,  d, m, s);		//경도 127-15-07.80101
	//타원체고  183.264이면 맞음

	//***************************  
	// 한국의 경위도를 WGS 경위도로 변환함
	//***************************
	phiB = CStaticCalculation::DMStoDEG(34.410435495); //삼각점 KH21 WGS 위도 위도 34도 41분 04.35495초
	lamB = CStaticCalculation::DMStoDEG(127.151535157); //경도 127도 15분 15.35157초
	//표고 156.46
	CStaticCalculation::BGPtoWGP(phiB, lamB, hB, true, phiW, lamW, hW);
	phi = CStaticCalculation::DEGtoDMS(phiW,  d, m, s);			//삼각점 KH21 WGS 위도 34-41-15.62137
	lam = CStaticCalculation::DEGtoDMS(lamW,  d, m, s);			//경도 127-15-07.80101
	//타원체고  183.264 이면 맞음

	return 0;
}

