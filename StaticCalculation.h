#pragma once

struct config
{
	std::wstring Editor;
	std::wstring Ver;
	short WGS; // 타원체
	// WGS->GP 7 parameters
	double dx;
	double dy;
	double dz;
	double omega;
	double phi;
	double kappa;
	double ds;
	short method; // 변환방법
	double dPhi;
	double dLam;
	double dH;
	// TM 변환 파라미터
	double r;
	double f;
	short zone;
	double phio;
	double lamo;
	double xo;
	double yo;
	double s; // 축척계수
	// UTM 변환 파라미터
	double Ur;
	double Uf;
	short Uzone;
	double Uphio;
	double Ulamo;
	double Uxo;
	double Uyo;
	double Us; // 축척계수
	short add; // 10.405초 가산유무
	short cor; // 보정데이터 파일에 따라 보정하는지 여부
};

//Moldensky/Bursa 법 변환에 필요한 변수 구조체
struct Moldensky_Bursa
{
	double TKAPPA;
	double TOMEGA;
	double tPhi;
	double tx;
	double ty;
	double TZ;
	double ts;
};

//Geoid data
struct Geoiddata
{
	double x;
	double y;
	double h;
	double w;
};


class CStaticCalculation
{
	//WGS 지심좌표를 사용자 지심좌표로 변환함, Bursa법
	static void TransBursa(double XW, double YW, double zW, Moldensky_Bursa bursa, double &xb, double &yb, double &zB);
	//WGS 지심좌표를 사용자 지심좌표로 변환함, Bursa법
	static void InverseBursa(double xb, double yb, double zB, Moldensky_Bursa bursa, double &XW, double &YW, double &zW);
	//WGS 지심좌표를 사용자 지심좌표로 변환함, Molodensky법
	static void TransMolod(double XW, double YW, double zW, Moldensky_Bursa molod, double &xb, double &yb, double &zB);
	//지심좌표를 사용자 WGS 지심좌표로 역 변환함, Molodensky법
	static void InverseMolod(double xb, double yb, double zB, Moldensky_Bursa molod, double &XW, double &YW, double &zW);
	//0 ~ 1 값으로 변환 //편평도가 299.1528... 로 입력 되었으면 0.003342....로 바꿈
	static void check(double &f);

	//=========================================================================================
	//함수 계산식 모름
	//
	static double fnSPHTMD(double ap, double bp, double cp, double dp, double ep, double sphi);
	//
	static double fnSPHSN(double a, double es, double sphi);
	//
	static double fnDENOM(double es, double sphi);
	//
	static double fnSPHSR(double a, double es, double sphi);
	//=============================================================================================

	//======================================
	//Geoid data
	static std::vector<Geoiddata>* WGSGeoid;
	static std::vector<Geoiddata>* BesselGeoid;
public:
	CStaticCalculation(void);
	~CStaticCalculation(void);

	//WGS 경위도를 WGS 지심좌표로 바꿈
	static void WGPtoWCTR(double phi, double lam, double h, double& X, double& Y, double& Z, int type=0);
	//BESSEL 경위도를 BESSEL 지심좌표로 바꿈
	static void BGPtoBCTR(double phi, double lam, double h, double &X, double &Y, double &Z);

	//경위도를 지심좌표로 바꿈
	static void GPtoCTR(double phi, double lam, double h, double a, double f1, double& X, double& Y, double& Z);

	//WGS 지심좌표를 WGS 위경도로 바꿈
	static void WCTRtoWGP(double X, double Y, double Z, double& phi, double& lam, double& h, int type=0);
	//BESSEL 지심좌표를 BESSEL 경위도로 바꿈
	static void BCTRtoBGP(double X, double Y, double Z, double &phi, double &lam, double &h);

	//지심좌표를 경위도 좌표로 바꿈
	static void CTRtoGP(double X, double Y, double Z, double a, double f1, double& phi, double& lam, double& h);

	//rad -> deg
	static double radtodeg(double radian);
	//deg -> rad
	static double degtorad(double degree);

	//WGS84 경위도를 임의의 사용자 타원체 경위도로 변환함(bTmode false Bursa법, true Molodensky법)
	static void WGPtoGP(double phiW, double lamW, double hW, double a, double f, bool bTmode, double &phiU, double &lamU, double &hU);

	//WGS 지심좌표를 BESSEL 지심좌표로 바꿈
	static void WCTRtoBCTR(double XW, double YW, double zW, bool bTmode,  double &xb, double &yb, double &zB);
	//BESSEL 지심좌표를 WGS 지심좌표로 바꿈
	static void BCTRtoWCTR(double xb, double yb, double zB, bool bTmode,  double &XW, double &YW, double &zW);

	//WGS84 경위도를 한국의 경위도로 변환함
	static void WGPtoBGP(double phiW, double lamW, double hW, bool bTmode,  double &phiB, double &lamB, double &hB);
	// 한국의 경위도를 WGS84 경위도로 변환함
	static void BGPtoWGP(double phiB, double lamB, double hB, bool bTmode,  double &phiW, double &lamW, double &hW);

	//DMS -> DEG로 변환
	static double DMStoDEG(double dms);
	//DEG -> DMS
	//리턴값은 d, m, s 값을 합친 값이 리턴된다.
	static double DEGtoDMS(double deg, short &d, short &m, double &s);

	// setPara 마지막 변수 변환법 설정
	//setpara(128.535, -482.401, -664.745, 2.2004, 0.2038, -3.483, -0.3281,true) ' 권대원논문 Moldensky
	//setpara(199.538, -467.589, -607.207, 2.2004, 0.2038, -3.483, -0.3281,false) ' 권대원논문 Bursa
	//setpara(127.046, -478.916, -665.615, -2.156, -2.341, 1.714, -5.626,true)  ' 임영빈논문
	//setpara(-146.44, 507.89, 608.46, 0, 0, 0, 0,true) ' 측량 작업규정 부호 바꾸기전
	//setpara(146.44, -507.89, -608.46, 0, 0, 0, 0,true) ' 측량 작업규정, 양호
	//setpara(-147#, 506, 687, 0, 0, 0, 0,true) ' 미국 프로그램 , Tokyo datum, south Korea
	//setPara(144.778, -503.702, -684.67, 0, 0, 0, 0, true) '임영빈 논문,  가장양호
	//setpara(105.627, -463.37, -643.258, 0, 0, 0, 0,true) 'GPS Korea, 양호
	static Moldensky_Bursa setPara(double dx, double dy, double dz, double omega, double phi, double kappa, double ds, bool bmode = true);

	//set WGS Geoid data
	static void setWGSGeoiddata();
	//set Bessel Geoid data
	static void setBesselGeoiddata();
	//위도와 경도로 부터 WGS geoid 고를 구함
	static double WGeoid(double &phi, double &lam);
	//위도와 경도로 부터 Bessel geoid 고를 구함
	static double BGeoid(double &phi, double &lam);


	//위성좌표를 TM좌표
	static void GPtoTM(double phi, double lam, double a, double f1, double x0, double y0, double phi0, double lam0, double ok, double &xn, double &ye);
	//TM 좌표를 위성좌표
	static void TMtoGP(double xn, double ye, double a, double f1, double x0, double y0, double phi0, double lam0, double ok, double &phi, double &lam);
	//WGS84 경위도를 한국의 직교좌표로 변환함
	static void WGPtoKTM(double phiW, double lamW, double hW, int izone, double dLam, double &xb, double &yb, double &hB);
	//BESSEL 경위도를 한국의 직교좌표로 변환
	static void BGPtoKTM(double phi, double lam, int izone, double dLam, double &X, double &Y);
	//한국의 직교좌표를 WGS84 경위도로 변환함
	static void KTMtoWGP(double xb, double yb, double hB, int izone, double dLam, double &phiW, double &lamW, double &hW);
	//한국의 직교좌표를 BESSEL 경위도로 변환
	static void KTMtoBGP(double X, double Y, int izone, double dLam, double &phi, double &lam);
};
