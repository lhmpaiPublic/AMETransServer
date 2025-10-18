#include "stdAfx.h"
#include "StaticCalculation.h"
#include <math.h>

#define PI 3.14159265

std::vector<Geoiddata>* CStaticCalculation::WGSGeoid=NULL;
std::vector<Geoiddata>* CStaticCalculation::BesselGeoid=NULL;

CStaticCalculation::CStaticCalculation(void)
{
}

CStaticCalculation::~CStaticCalculation(void)
{
}

//WGS 경위도를 WGS 지심좌표로 바꿈
void CStaticCalculation::WGPtoWCTR(double phi, double lam, double h, double& X, double& Y, double& Z, int type)
{
	double AW = 0.0;
	double FW = 0.0;
	if(0 == type)
	{
		AW = 6378137.0;
		FW = 298.257223563;
	}
	else
	{
		AW = 6378137.0;
		FW = 298.257222101;
	}
	GPtoCTR(phi, lam, h, AW, FW, X, Y, Z);
}
void CStaticCalculation::BGPtoBCTR(double phi, double lam, double h, double &X, double &Y, double &Z)
{
	//BESSEL 경위도를 BESSEL 지심좌표로 바꿈
	//입력
	//phi# : 위도 (각도단위)
	//lam# : 경도
	//h#   : 타원체고
	//계산
	//x#, y#, z# : 지심좌표

	double AB = 6377397.155;
	double FB = 1 / 299.152813;

	GPtoCTR(phi, lam, h, AB, FB, X, Y, Z);
}
void CStaticCalculation::GPtoCTR(double phi, double lam, double h, double a, double f1, double& X, double& Y, double& Z)
{
	//경위도를 지심좌표로 바꿈
	//입력 parameter
	//phi#  : 위도
	//lam#  : 경도
	//a#    : 장반경
	//f#    : 편평율 (1/299.....)
	//계산 결과
	//x#, y#, z# : 지심좌표  x(north), y(east), z

	double n = 0.0;
	double b = 0.0;
	double slam = 0.0;
	double degrad = 0.0;
	double sphi = 0.0;
	double recf = 0.0;
	double es = 0.0;
	double f = 0.0;

	if(f1 > 1)
	{
		f = 1.0/f1;
	}
	else
	{
		f = f1;
	}
	degrad = atan(1.0) / 45.0;
	sphi = phi * degrad;
	slam = lam * degrad;

	//단반경 b#, 횡곡률 반경 N의 계산
	//** SEMI MAJOR AXIS - B **
	recf = 1 / f;
	b = a * (recf - 1) / recf;
	es = (pow(a, 2.0) - pow(b, 2.0)) / pow(a, 2.0);

	//횡곡률 반경
	n = a / sqrt(1 - es * pow(sin(sphi), 2.0));

	//x, y, z의 계산
	X = (n + h) * cos(sphi) * cos(slam);
	Y = (n + h) * cos(sphi) * sin(slam);
	Z = ((pow(b, 2.0) / pow(a, 2.0)) * n + h) * sin(sphi);
}

//WGS 지심좌표를 WGS 위경도로 바꿈
void CStaticCalculation::WCTRtoWGP(double X, double Y, double Z, double& phi, double& lam, double& h, int type)
{
	double AW = 0.0;
	double FW = 0.0;
	if(0 == type)
	{
		AW = 6378137.0;
		FW = 298.257223563;
	}
	else
	{
		AW = 6378137.0;
		FW = 298.257222101;
	}
	CTRtoGP(X, Y, Z, AW, FW, phi, lam, h);
}
void CStaticCalculation::BCTRtoBGP(double X, double Y, double Z, double &phi, double &lam, double &h)
{
	//BESSEL 지심좌표를 BESSEL 경위도로 바꿈
	//입력
	//x#, y#, z# : 지심좌표
	//계산
	//phi# : 위도 (각도단위)
	//lam# : 경도
	//h#   : 타원체고
	//**********************************

	double AB = 6377397.155;
	double FB = 1.0 / 299.152813;

	CTRtoGP(X, Y, Z, AB, FB, phi, lam, h);
}

void CStaticCalculation::CTRtoGP(double X, double Y, double Z, double a, double f1, double& phi, double& lam, double& h)
{
	//지심좌표를 경위도 좌표로 바꿈
	//입력 parameter
	//x#, y#, z# : 지심좌표  x(north), y(east), z
	//a#    : 장반경
	//f#    : 편평율 (1/299.....)
	//계산 결과
	//phi#  : 위도
	//lam#  : 경도

	double t1 = 0;
	double n = 0;
	double b = 0;
	double slam = 0;
	double sphiold = 0;
	double degrad = 0;
	double sphinew = 0;
	double recf = 0;
	double es = 0;
	double p = 0;
	double f = 0;
	int icount = 0;

	try{
		if(f1 > 1)
		{
			f = 1.0/f1;
		}
		else
		{
			f = f1;
		}
		degrad = atan(1.0) / 45.0;

		// 단반경 b#, 횡곡률 반경 N의 계산
		//     ** SEMI MAJOR AXIS - B **
		recf = 1 / f;
		b = a * (recf - 1) / recf;
		es = (pow(a, 2) - pow(b, 2)) / pow(a, 2);

		//경도 계산
		slam = atan(Y / X);

		//위도 및 타원체 높이 계산
		p = sqrt(X * X + Y * Y);

		//1차 추정값
		n = a;
		h = 0;
		sphiold = 0;
		//오차가 10^-12이내 일때까지 반복계산
		icount = 0;

		do
		{

			icount = icount + 1;
			t1 = pow(pow(b, 2) / pow(a, 2) * n + h, 2) - pow(Z, 2);
			t1 = Z / sqrt(t1);
			sphinew = atan(t1);
			if (abs(sphinew - sphiold) < 1E-18)
			{
				break;
			}
			// 새 횡곡률 반경 및 h
			n = a / sqrt(1 - es * pow(sin(sphinew), 2.0));

			h = p / cos(sphinew) - n;
			sphiold = sphinew;

			if (icount > 30)
			{
				break;
			}
		} while (true);
		phi = sphinew / degrad;
		lam = slam / degrad;
		if (X < 0) // 90도 - 270 범위
		{
			lam = 180 + lam;
		}
		if (lam < 0) // 270도 - 360 범위
		{
			lam = 360 + lam;
		}
	}
	catch(bool e)
	{
		if(e == false)
		{
			phi = 0.0;
			lam = 0.0;
		}
	}
}

double CStaticCalculation::radtodeg(double radian)
{
	return radian*(180/PI);

}

double CStaticCalculation::degtorad(double degree)
{
	return degree*(PI/180);
}

void CStaticCalculation::TransBursa(double XW, double YW, double zW, Moldensky_Bursa bursa, double &xb, double &yb, double &zB)
{
	//WGS 지심좌표를 사용자 지심좌표로 변환함, Bursa법
	//입력
	//xw,yw,zw : WGS 지심좌표
	//계산
	//xb,yb,zb : 사용자 지심좌표

	//XB = (1+ts){R}XW + tx 임

	xb = (1.0 + bursa.ts) * (XW + bursa.TKAPPA * YW - bursa.tPhi * zW) + bursa.tx;
	yb = (1.0 + bursa.ts) * (-bursa.TKAPPA * XW + YW + bursa.TOMEGA * zW) + bursa.ty;
	zB = (1.0 + bursa.ts) * (bursa.tPhi * XW - bursa.TOMEGA * YW + zW) + bursa.TZ;

}

void CStaticCalculation::InverseBursa(double xb, double yb, double zB, Moldensky_Bursa bursa, double &XW, double &YW, double &zW)
{
	//지심좌표를 사용자 WGS 지심좌표로 역 변환함, Bursa법
	//입력
	//xb,yb,zb : 사용자 지심좌표
	//계산
	//xw,yw,zw : WGS 지심좌표

	//XW = 1/(1+ts) {R}^-1 {XB - tx} 임
	double yt = 0;
	double xt = 0;
	double zt = 0;
	xt = xb - bursa.tx;
	yt = yb - bursa.ty;
	zt = zB - bursa.TZ;

	XW = 1.0 / (1.0 + bursa.ts) * (xt - bursa.TKAPPA * yt + bursa.tPhi * zt);
	YW = 1.0 / (1.0 + bursa.ts) * (bursa.TKAPPA * xt + yt - bursa.TOMEGA * zt);
	zW = 1.0 / (1.0 + bursa.ts) * (-bursa.tPhi * xt + bursa.TOMEGA * yt + zt);

}

void CStaticCalculation::TransMolod(double XW, double YW, double zW, Moldensky_Bursa molod, double &xb, double &yb, double &zB)
{
	//WGS 지심좌표를 사용자 지심좌표로 변환함, Molodensky법
	//입력
	//xw,yw,zw : WGS 지심좌표
	//계산
	//xb,yb,zb : 사용자 지심좌표

	//XB = (1+ts){R}XW + tx 임

	xb = XW + (1.0 + molod.ts) * (molod.TKAPPA * YW - molod.tPhi * zW) + molod.tx;
	yb = YW + (1.0 + molod.ts) * (-molod.TKAPPA * XW + molod.TOMEGA * zW) + molod.ty;
	zB = zW + (1.0 + molod.ts) * (molod.tPhi * XW - molod.TOMEGA * YW) + molod.TZ;

}

void CStaticCalculation::InverseMolod(double xb, double yb, double zB, Moldensky_Bursa molod, double &XW, double &YW, double &zW)
{
	//지심좌표를 사용자 WGS 지심좌표로 역 변환함, Molodensky법
	//입력
	//xb,yb,zb : 사용자 지심좌표
	//계산
	//xw,yw,zw : WGS 지심좌표

	//XW = 1/(1+ts) {R}^-1 {XB - tx} 임
	double yt = 0;
	double xt = 0;
	double zt = 0;

	xt = (xb - molod.tx) * (1.0 + molod.ts);
	yt = (yb - molod.ty) * (1.0 + molod.ts);
	zt = (zB - molod.TZ) * (1.0 + molod.ts);

	XW = 1.0 / (1.0 + molod.ts) * (xt - molod.TKAPPA * yt + molod.tPhi * zt);
	YW = 1.0 / (1.0 + molod.ts) * (molod.TKAPPA * xt + yt - molod.TOMEGA * zt);
	zW = 1.0 / (1.0 + molod.ts) * (-molod.tPhi * xt + molod.TOMEGA * yt + zt);

}

//WGS84 경위도를 임의의 사용자 타원체 경위도로 변환함
void CStaticCalculation::WGPtoGP(double phiW, double lamW, double hW, double a, double f, bool bTmode, double &phiU, double &lamU, double &hU)
{
	//WGS84 경위도를 임의의 사용자 타원체 경위도로 변환함
	//입력
	//phiW  : WGS 84의 위도
	//lamW  : WGS 84의 경도
	//hW    : WGS 84의 타원체 고
	//imode : 변환방법
	//    1 : Molodensky 법
	//    2 : Bursa 법

	//계산
	//phiU  : 사용자 타원체 위도
	//lamU  : 사용자 타원체 경도
	//hU    : 사용자 타원체 고
	double yU = 0;
	double zW = 0;
	double XW = 0;
	double YW = 0;
	double xU = 0;
	double zU = 0;

	//먼저 WGS84경위도를 WGS84 지심좌표로 변환한다
	WGPtoWCTR(phiW, lamW, hW, XW, YW, zW, 0);

	//WGS84 지심좌표를 사용자 타원체 지심좌표로 변환한다.

	//Molodensky법 setPara(144.778, -503.702, -684.67, 0, 0, 0, 0, true) 사용

	// setPara 마지막 변수 변환법 설정
	//setpara(128.535, -482.401, -664.745, 2.2004, 0.2038, -3.483, -0.3281,true) ' 권대원논문 Moldensky
	//setpara(199.538, -467.589, -607.207, 2.2004, 0.2038, -3.483, -0.3281,false) ' 권대원논문 Bursa
	//setpara(127.046, -478.916, -665.615, -2.156, -2.341, 1.714, -5.626,true)  ' 임영빈논문
	//setpara(-146.44, 507.89, 608.46, 0, 0, 0, 0,true) ' 측량 작업규정 부호 바꾸기전
	//setpara(146.44, -507.89, -608.46, 0, 0, 0, 0,true) ' 측량 작업규정, 양호
	//setpara(-147#, 506, 687, 0, 0, 0, 0,true) ' 미국 프로그램 , Tokyo datum, south Korea
	//setPara(144.778, -503.702, -684.67, 0, 0, 0, 0, true) '임영빈 논문,  가장양호
	//setpara(105.627, -463.37, -643.258, 0, 0, 0, 0,true) 'GPS Korea, 양호

	//Bursa 법
	if (bTmode == false)
	{
		//Moldensky_Bursa bursa;
		//TransBursa(XW, YW, zW, bursa, xU, yU, zU);
	}
	//Molodensky법
	else
	{
		//Moldensky_Bursa molod;
		//TransMolod(XW, YW, zW, molod, xU, yU, zU);
	}

	//사용자 타원체 지심좌표를 사용자 타원체 경위도로 변환한다
	CTRtoGP(xU, yU, zU, a, f, phiU, lamU, hU);
}

void CStaticCalculation::WCTRtoBCTR(double XW, double YW, double zW, bool bTmode,  double &xb, double &yb, double &zB)
{
	//WGS 지심좌표를 BESSEL 지심좌표로 바꿈
	//입력
	//xw, yw, zw :WGS 지심좌표
	//imode : 변환방법
	//    1 : Molodensky 법
	//    2 : Bursa 법
	//계산
	//xb, yb, zb :BESSEL 지심좌표

	//Molodensky법 setPara(144.778, -503.702, -684.67, 0, 0, 0, 0, true) 사용

	// setPara 마지막 변수 
	//setpara(128.535, -482.401, -664.745, 2.2004, 0.2038, -3.483, -0.3281,true) ' 권대원논문 Moldensky
	//setpara(199.538, -467.589, -607.207, 2.2004, 0.2038, -3.483, -0.3281,false) ' 권대원논문 Bursa
	//setpara(127.046, -478.916, -665.615, -2.156, -2.341, 1.714, -5.626,true)  ' 임영빈논문
	//setpara(-146.44, 507.89, 608.46, 0, 0, 0, 0,true) ' 측량 작업규정 부호 바꾸기전
	//setpara(146.44, -507.89, -608.46, 0, 0, 0, 0,true) ' 측량 작업규정, 양호
	//setpara(-147#, 506, 687, 0, 0, 0, 0,true) ' 미국 프로그램 , Tokyo datum, south Korea
	//setPara(144.778, -503.702, -684.67, 0, 0, 0, 0, true) '임영빈 논문,  가장양호
	//setpara(105.627, -463.37, -643.258, 0, 0, 0, 0,true) 'GPS Korea, 양호

	//Bursa 법
	if (bTmode == false)
	{
		//Moldensky_Bursa bursa;
		//TransBursa(XW, YW, zW, bursa, xb, yb, zB);
	}
	//Molodensky법
	else
	{
		Moldensky_Bursa molod = setPara(144.778, -503.702, -684.67, 0, 0, 0, 0, 1);
		TransMolod(XW, YW, zW, molod, xb, yb, zB);
	}

}

void CStaticCalculation::BCTRtoWCTR(double xb, double yb, double zB, bool bTmode,  double &XW, double &YW, double &zW)
{
	//BESSEL 지심좌표를 WGS 지심좌표로 바꿈
	//입력
	//xb, yb, zb :BESSEL 지심좌표
	//계산
	//xw, yw, zw :WGS 지심좌표

	//Molodensky법 setPara(144.778, -503.702, -684.67, 0, 0, 0, 0, true) 사용

	// setPara 마지막 변수 
	//setpara(128.535, -482.401, -664.745, 2.2004, 0.2038, -3.483, -0.3281,true) ' 권대원논문 Moldensky
	//setpara(199.538, -467.589, -607.207, 2.2004, 0.2038, -3.483, -0.3281,false) ' 권대원논문 Bursa
	//setpara(127.046, -478.916, -665.615, -2.156, -2.341, 1.714, -5.626,true)  ' 임영빈논문
	//setpara(-146.44, 507.89, 608.46, 0, 0, 0, 0,true) ' 측량 작업규정 부호 바꾸기전
	//setpara(146.44, -507.89, -608.46, 0, 0, 0, 0,true) ' 측량 작업규정, 양호
	//setpara(-147#, 506, 687, 0, 0, 0, 0,true) ' 미국 프로그램 , Tokyo datum, south Korea
	//setPara(144.778, -503.702, -684.67, 0, 0, 0, 0, true) '임영빈 논문,  가장양호
	//setpara(105.627, -463.37, -643.258, 0, 0, 0, 0,true) 'GPS Korea, 양호

	//Bursa 법
	if (bTmode == false)
	{
		//Moldensky_Bursa bursa;
		//InverseBursa(xb, yb, zB, bursa, XW, YW, zW);
	}
	//Molodensky법
	else
	{
		Moldensky_Bursa molod = setPara(144.778, -503.702, -684.67, 0, 0, 0, 0, 1);
		InverseMolod(xb, yb, zB, molod, XW, YW, zW);
	}

}

//WGS84 경위도를 한국의 경위도로 변환함
void CStaticCalculation::WGPtoBGP(double phiW, double lamW, double hW, bool bTmode,  double &phiB, double &lamB, double &hB)
{
	//WGS84 경위도를 한국의 경위도로 변환함
	//입력
	//phiW  : WGS 84의 위도
	//lamW  : WGS 84의 경도
	//hW    : WGS 84의 타원체 고
	//imode : 변환방법
	//    1 : Molodensky 법
	//    2 : Bursa 법

	//계산
	//phiB  : BESSEL의 위도
	//lamB  : BESSEL의 경도
	//hB    : BESSEL의 타원체 고
	double yb = 0;
	double zW = 0;
	double XW = 0;
	double YW = 0;
	double xb = 0;
	double zB = 0;

	//먼저 WGS84경위도를 WGS84 지심좌표로 변환한다
	WGPtoWCTR(phiW, lamW, hW, XW, YW, zW);

	//
	//WGS84 지심좌표를 베셀 지심좌표로 변환한다.
	WCTRtoBCTR(XW, YW, zW, bTmode, xb, yb, zB);

	//베셀 지심좌표를 베셀 경위도로 변환한다
	BCTRtoBGP(xb, yb, zB, phiB, lamB, hB);

}

// 한국의 경위도를 WGS84 경위도로 변환함
void CStaticCalculation::BGPtoWGP(double phiB, double lamB, double hB, bool bTmode,  double &phiW, double &lamW, double &hW)
{
	// 한국의 경위도를 WGS84 경위도로 변환함
	// 입력
	// phiB  : BESSEL의 위도
	// lamB  : BESSEL의 경도
	// hB    : BESSEL의 타원체 고
	// imode : 변환방법
	//     1 : Molodensky 법
	//     2 : Bursa 법

	// 계산
	// phiW  : WGS 84의 위도
	// lamW  : WGS 84의 경도
	// hW    : WGS 84의 타원체 고
	double yb = 0;
	double zW = 0;
	double XW = 0;
	double YW = 0;
	double xb = 0;
	double zB = 0;

	//먼저 베셀 경위도를 베셀 지심좌표로 변환한다
	BGPtoBCTR(phiB, lamB, hB, xb, yb, zB);

	//베셀 지심좌표를 WGS84 지심좌표로 변환한다.
	BCTRtoWCTR(xb, yb, zB, bTmode, XW, YW, zW);

	//WGS84 지심좌표를 WGS84경위도로 변환한다
	WCTRtoWGP(XW, YW, zW, phiW, lamW, hW, 0);

}

double CStaticCalculation::DMStoDEG(double dms)
{
	//각도 도 분 초를 도로 고침

	//입력
	//도 분 초가 십진수 형태로 표시됨 즉 dms : ddd.mmssssss.... 형식
	//34.410418481  즉 34도 41분 04.18481초가 입력되면

	//계산결과
	//34.6844957796가 됨
	//double 형을 char로 바꿈

	double deg = 0;
	int dec =0 , sign = 0;
	//ecvt, _ecvt_s 사용 경고
	char* cDouble = _ecvt(dms, 14, &dec, &sign);
	//끝 부분 0을 제거한다.
	int idec = 0;
	for(int i = 14-1; i >=0; i--)
	{
		if(*(cDouble+i) == '0')
		{
			idec++;
		}
		else
		{
			break;
		}
	}
	//뒤부분의 0을 제거
	*(cDouble+14-idec) = '\0';
	//도, 분 초 단위로 문자를 자름
	std::string strDouble = cDouble;
	std::string strd = strDouble.substr(0, dec);
	std::string strm = strDouble.substr(dec, 2);
	std::string strs = strDouble.substr(dec+2, strDouble.size());
	strs.insert(2, ".");
	//도 분 초를 계산한다.
	short sd = std::atoi(strd.c_str());
	double sm = std::atoi(strm.c_str()) /60.0 ;
	double ss = strtod(strs.c_str(), 0) / 3600.0;

	//계산 합친값
	deg = sd + sm + ss;

	// 값이 음수일 경우
	if(sign > 0)
	{
		deg *= -1;
	}
	return deg;

}

double CStaticCalculation::DEGtoDMS(double deg, short &d, short &m, double &s)
{
	//각도를 도 도 분 초로 고침

	//입력
	//34.6844957796을 입력하면

	//계산결과
	//34도 41분 04.18481초가 됨
	// d가 0인 경우 -값을 넘겨 줄 수 없기 때문에 부호(isign)을 넘겨줌

	double dms = 0;
	double degtemp = deg;
	short sdd = 0;
	short smm = 0;
	double dss = 0;

	int dec =0 , sign = 0;
	//ecvt, _ecvt_s 사용 경고
	char* cDouble = _ecvt(degtemp, 16, &dec, &sign);
	//끝 부분 0을 제거한다.
	int idec = 0;
	for(int i = 16-1; i >=0; i--)
	{
		if(*(cDouble+i) == '0')
		{
			idec++;
		}
		else
		{
			break;
		}
	}
	//뒤부분의 0을 제거
	*(cDouble+16-idec) = '\0';

	//d 추출
	std::string strDouble = cDouble;
	sdd = std::atoi(strDouble.substr(0, dec).c_str());	
	//d(도)는 음수 일 경우 -곱한다.
	d = sdd;
	std::string strm = std::string("0.") + strDouble.substr(dec, strDouble.size());

	//정확한 값 추출하기 위해 다시 한번 짜른다.
	degtemp = strtod(strm.c_str(), 0) * 60.0;

	//부호값은 필요없으므로 임시변수 선언
	int sign_0 = 0;
	//ecvt, _ecvt_s 사용 경고
	cDouble = _ecvt(degtemp, 16, &dec, &sign);

	//끝 부분 0을 제거한다.
	idec = 0;
	for(int i = 16-1; i >=0; i--)
	{
		if(*(cDouble+i) == '0')
		{
			idec++;
		}
		else
		{
			break;
		}
	}
	//뒤부분의 0을 제거
	*(cDouble+16-idec) = '\0';

	//m 추출
	strDouble = cDouble;
	smm = std::atoi(strDouble.substr(0, dec).c_str());	
	m = smm;
	std::string strs = std::string("0.") + strDouble.substr(dec, strDouble.size());

	//s 추출
	dss = strtod(strs.c_str(), 0) * 60.0;
	s = dss;

	//dms 구하기
	dms = sdd + (double)(smm/100.0) + (double)(dss/10000.0);
	return dms;

}

Moldensky_Bursa CStaticCalculation::setPara(double dx, double dy, double dz, double omega, double phi, double kappa, double ds, bool bmode)
{
	//좌표변환 7개의 parameter를 설정함
	//dx,dy,dz : 변위 성분
	//omega, phi, kappa : 회전성분 (초 단위)
	//ds : 축척 (1e-6 단위임)
	//XB = (1+ts){R}XW + tx 임
	//imode : 변환방법
	//    1 : Molodensky 법
	//    2 : Bursa 법
	//프로젝트 파일 열거나 새 프로젝트 파일 만들때
	//자표변환설정에서 확인 눌렀을때

	//struct Moldensky_Bursa
	//{
	//	double TKAPPA;
	//	double TOMEGA;
	//	double tPhi;
	//	double tx;
	//	double ty;
	//	double TZ;
	//	double ts;
	//};
	Moldensky_Bursa param;
	double degrad;

	degrad = atan(1.0) / 45.0;

	param.tx = dx;
	param.ty = dy;
	param.TZ = dz;
	param.TOMEGA = omega / 3600 * degrad;
	param.tPhi = phi / 3600 * degrad;
	param.TKAPPA = kappa / 3600 * degrad;
	param.ts = ds * 0.000001;

	return param;
}

void CStaticCalculation::setWGSGeoiddata()
{
	if(WGSGeoid == NULL)
	{
		WGSGeoid = new std::vector<Geoiddata>(25);

		(*WGSGeoid)[0].x = 34;
		(*WGSGeoid)[0].y = 126;
		(*WGSGeoid)[0].h = 24.5;
		(*WGSGeoid)[0].w = 3;

		(*WGSGeoid)[1].x = 35;
		(*WGSGeoid)[1].y = 126;
		(*WGSGeoid)[1].h = 23.8;
		(*WGSGeoid)[1].w = 2;

		(*WGSGeoid)[2].x = 36;
		(*WGSGeoid)[2].y = 126;
		(*WGSGeoid)[2].h = 23.3;
		(*WGSGeoid)[2].w = 2;

		(*WGSGeoid)[3].x = 37;
		(*WGSGeoid)[3].y = 126;
		(*WGSGeoid)[3].h = 22.7;
		(*WGSGeoid)[3].w = 2;

		(*WGSGeoid)[4].x = 38;
		(*WGSGeoid)[4].y = 126;
		(*WGSGeoid)[4].h = 22.9;
		(*WGSGeoid)[4].w = 3;

		(*WGSGeoid)[5].x = 34;
		(*WGSGeoid)[5].y = 127;
		(*WGSGeoid)[5].h = 26.2;
		(*WGSGeoid)[5].w = 2;

		(*WGSGeoid)[6].x = 35;
		(*WGSGeoid)[6].y = 127;
		(*WGSGeoid)[6].h = 26;
		(*WGSGeoid)[6].w = 1;

		(*WGSGeoid)[7].x = 36;
		(*WGSGeoid)[7].y = 127;
		(*WGSGeoid)[7].h = 25;
		(*WGSGeoid)[7].w = 1;

		(*WGSGeoid)[8].x = 37;
		(*WGSGeoid)[8].y = 127;
		(*WGSGeoid)[8].h = 24;
		(*WGSGeoid)[8].w = 1;

		(*WGSGeoid)[9].x = 38;
		(*WGSGeoid)[9].y = 127;
		(*WGSGeoid)[9].h = 23.8;
		(*WGSGeoid)[9].w = 2;

		(*WGSGeoid)[10].x = 34;
		(*WGSGeoid)[10].y = 128;
		(*WGSGeoid)[10].h = 27.8;
		(*WGSGeoid)[10].w = 2;

		(*WGSGeoid)[11].x = 35;
		(*WGSGeoid)[11].y = 128;
		(*WGSGeoid)[11].h = 28.5;
		(*WGSGeoid)[11].w = 1;

		(*WGSGeoid)[12].x = 36;
		(*WGSGeoid)[12].y = 128;
		(*WGSGeoid)[12].h = 28;
		(*WGSGeoid)[12].w = 1;

		(*WGSGeoid)[13].x = 37;
		(*WGSGeoid)[13].y = 128;
		(*WGSGeoid)[13].h = 27;
		(*WGSGeoid)[13].w = 1;

		(*WGSGeoid)[14].x = 38;
		(*WGSGeoid)[14].y = 128;
		(*WGSGeoid)[14].h = 25.8;
		(*WGSGeoid)[14].w = 2;

		(*WGSGeoid)[15].x = 34;
		(*WGSGeoid)[15].y = 129;
		(*WGSGeoid)[15].h = 28.8;
		(*WGSGeoid)[15].w = 2;

		(*WGSGeoid)[16].x = 35;
		(*WGSGeoid)[16].y = 129;
		(*WGSGeoid)[16].h = 29.3;
		(*WGSGeoid)[16].w = 1;

		(*WGSGeoid)[17].x = 36;
		(*WGSGeoid)[17].y = 129;
		(*WGSGeoid)[17].h = 29.7;
		(*WGSGeoid)[17].w = 1;

		(*WGSGeoid)[18].x = 37;
		(*WGSGeoid)[18].y = 129;
		(*WGSGeoid)[18].h = 28.8;
		(*WGSGeoid)[18].w = 1;

		(*WGSGeoid)[19].x = 38;
		(*WGSGeoid)[19].y = 129;
		(*WGSGeoid)[19].h = 27;
		(*WGSGeoid)[19].w = 2;

		(*WGSGeoid)[20].x = 34;
		(*WGSGeoid)[20].y = 130;
		(*WGSGeoid)[20].h = 29.3;
		(*WGSGeoid)[20].w = 3;

		(*WGSGeoid)[21].x = 35;
		(*WGSGeoid)[21].y = 130;
		(*WGSGeoid)[21].h = 29.4;
		(*WGSGeoid)[21].w = 2;

		(*WGSGeoid)[22].x = 36;
		(*WGSGeoid)[22].y = 130;
		(*WGSGeoid)[22].h = 29.4;
		(*WGSGeoid)[22].w = 2;

		(*WGSGeoid)[23].x = 37;
		(*WGSGeoid)[23].y = 130;
		(*WGSGeoid)[23].h = 28.9;
		(*WGSGeoid)[23].w = 2;

		(*WGSGeoid)[24].x = 38;
		(*WGSGeoid)[24].y = 130;
		(*WGSGeoid)[24].h = 27.8;
		(*WGSGeoid)[24].w = 3;
	}

}

void CStaticCalculation::setBesselGeoiddata()
{

	if(BesselGeoid == NULL)
	{
		BesselGeoid = new std::vector<Geoiddata>(25);

		(*BesselGeoid)[0].x = 34;
		(*BesselGeoid)[0].y = 126;
		(*BesselGeoid)[0].h = -50;
		(*BesselGeoid)[0].w = 3;

		(*BesselGeoid)[1].x = 35;
		(*BesselGeoid)[1].y = 126;
		(*BesselGeoid)[1].h = -55;
		(*BesselGeoid)[1].w = 2;

		(*BesselGeoid)[2].x = 36;
		(*BesselGeoid)[2].y = 126;
		(*BesselGeoid)[2].h = -60;
		(*BesselGeoid)[2].w = 2;

		(*BesselGeoid)[3].x = 37;
		(*BesselGeoid)[3].y = 126;
		(*BesselGeoid)[3].h = -64;
		(*BesselGeoid)[3].w = 2;

		(*BesselGeoid)[4].x = 38;
		(*BesselGeoid)[4].y = 126;
		(*BesselGeoid)[4].h = -65;
		(*BesselGeoid)[4].w = 3;

		(*BesselGeoid)[5].x = 34;
		(*BesselGeoid)[5].y = 127;
		(*BesselGeoid)[5].h = -46;
		(*BesselGeoid)[5].w = 2;

		(*BesselGeoid)[6].x = 35;
		(*BesselGeoid)[6].y = 127;
		(*BesselGeoid)[6].h = -49;
		(*BesselGeoid)[6].w = 1;

		(*BesselGeoid)[7].x = 36;
		(*BesselGeoid)[7].y = 127;
		(*BesselGeoid)[7].h = -56;
		(*BesselGeoid)[7].w = 1;

		(*BesselGeoid)[8].x = 37;
		(*BesselGeoid)[8].y = 127;
		(*BesselGeoid)[8].h = -63;
		(*BesselGeoid)[8].w = 1;

		(*BesselGeoid)[9].x = 38;
		(*BesselGeoid)[9].y = 127;
		(*BesselGeoid)[9].h = -65;
		(*BesselGeoid)[9].w = 2;

		(*BesselGeoid)[10].x = 34;
		(*BesselGeoid)[10].y = 128;
		(*BesselGeoid)[10].h = -43;
		(*BesselGeoid)[10].w = 2;

		(*BesselGeoid)[11].x = 35;
		(*BesselGeoid)[11].y = 128;
		(*BesselGeoid)[11].h = -45;
		(*BesselGeoid)[11].w = 1;

		(*BesselGeoid)[12].x = 36;
		(*BesselGeoid)[12].y = 128;
		(*BesselGeoid)[12].h = -52;
		(*BesselGeoid)[12].w = 1;

		(*BesselGeoid)[13].x = 37;
		(*BesselGeoid)[13].y = 128;
		(*BesselGeoid)[13].h = -58;
		(*BesselGeoid)[13].w = 1;

		(*BesselGeoid)[14].x = 38;
		(*BesselGeoid)[14].y = 128;
		(*BesselGeoid)[14].h = -62;
		(*BesselGeoid)[14].w = 2;

		(*BesselGeoid)[15].x = 34;
		(*BesselGeoid)[15].y = 129;
		(*BesselGeoid)[15].h = -42;
		(*BesselGeoid)[15].w = 2;

		(*BesselGeoid)[16].x = 35;
		(*BesselGeoid)[16].y = 129;
		(*BesselGeoid)[16].h = -42;
		(*BesselGeoid)[16].w = 1;

		(*BesselGeoid)[17].x = 36;
		(*BesselGeoid)[17].y = 129;
		(*BesselGeoid)[17].h = -47;
		(*BesselGeoid)[17].w = 1;

		(*BesselGeoid)[18].x = 37;
		(*BesselGeoid)[18].y = 129;
		(*BesselGeoid)[18].h = -52;
		(*BesselGeoid)[18].w = 1;

		(*BesselGeoid)[19].x = 38;
		(*BesselGeoid)[19].y = 129;
		(*BesselGeoid)[19].h = -60;
		(*BesselGeoid)[19].w = 2;

		(*BesselGeoid)[20].x = 34;
		(*BesselGeoid)[20].y = 130;
		(*BesselGeoid)[20].h = -42;
		(*BesselGeoid)[20].w = 3;

		(*BesselGeoid)[21].x = 35;
		(*BesselGeoid)[21].y = 130;
		(*BesselGeoid)[21].h = -42;
		(*BesselGeoid)[21].w = 2;

		(*BesselGeoid)[22].x = 36;
		(*BesselGeoid)[22].y = 130;
		(*BesselGeoid)[22].h = -44;
		(*BesselGeoid)[22].w = 2;

		(*BesselGeoid)[23].x = 37;
		(*BesselGeoid)[23].y = 130;
		(*BesselGeoid)[23].h = -48;
		(*BesselGeoid)[23].w = 2;

		(*BesselGeoid)[24].x = 38;
		(*BesselGeoid)[24].y = 130;
		(*BesselGeoid)[24].h = -53;
		(*BesselGeoid)[24].w = 3;
	}

}

double CStaticCalculation::WGeoid(double &phi, double &lam)
{
	//위도와 경도로 부터 WGS geoid 고를 구함
	//지오이드고는 지역에 따라서 차이가 있으며
	//또 매개변수에 따라서도 차이가 있으므로 매개 변수가 바뀌면
	//본 function도 수정 되어야 함
	//본 function은 개략치이며, 앞으로 많은 연구가 필요함
	double gH = 0;
	double L = 0;
	double cl = 0;

	if(WGSGeoid != NULL)
	{
		for (int i = 0; i < 15; i++)
		{
			L = sqrt(pow(phi - (*WGSGeoid)[i].x, 2) + pow(lam - (*WGSGeoid)[i].y, 2));
			//0 double int형변환 비교(비교 찾아서 수정 필요)
			if (static_cast<int>(L*1000000) == 0)
			{
				L = 0.00001;
			}
			gH = gH + (*WGSGeoid)[i].w * (*WGSGeoid)[i].h / (pow(L, 2));
			cl = cl + (*WGSGeoid)[i].w / (pow(L, 2));
		}
		gH = gH / cl;

	}
	return (gH);

}

double CStaticCalculation::BGeoid(double &phi, double &lam)
{
	//위도와 경도로 부터 Bessel geoid 고를 구함
	//지오이드고는 지역에 따라서 차이가 있으며
	//또 매개변수에 따라서도 차이가 있으므로 매개 변수가 바뀌면
	//본 function도 수정 되어야 함
	//본 function은 개략치이며, 앞으로 많은 연구가 필요함
	double gH = 0;
	double L = 0;
	double cl = 0;

	if(BesselGeoid != NULL)
	{
		for (int i = 0; i < 15; i++)
		{
			L = sqrt(pow(phi - (*BesselGeoid)[i].x, 2) + pow(lam - (*BesselGeoid)[i].y, 2));
			//0 double int형변환 비교(비교 찾아서 수정 필요)
			if (static_cast<int>(L*1000000) == 0)
			{
				L = 0.00001;
			}
			gH = gH + (*BesselGeoid)[i].w * (*BesselGeoid)[i].h / (pow(L, 2));
			cl = cl + (*BesselGeoid)[i].w / (pow(L, 2));
		}
		gH = gH / cl;

	}
	return (gH);

}

void CStaticCalculation::check(double &f)
{
	// 편평도가 299.1528... 로 입력 되었으면 0.003342....로 바꿈
	if (f > 1)
	{
		f = 1 / f;
	}
}

void CStaticCalculation::GPtoTM(double phi, double lam, double a, double f1, double x0, double y0, double phi0, double lam0, double ok, double &xn, double &ye)
{
	//
	// ----------------------------------------------------------------------------
	//Invalid_string_refer_to_original_code
	//Invalid_string_refer_to_original_code
	//Invalid_string_refer_to_original_code
	// 한국및 일반적인 TM좌표변환에 사용될 수 있도록 고침
	// zone을 없애고, 원점의 좌표및 축척계수를 입력받아 계산함 99.12
	// 지오그룹 장찬수 561-3131
	//-----------------------------------------------------------------------------
	//
	//Invalid_string_refer_to_original_code
	//-----------------------------------------------------------------------------
	// FUNCTIONAL DESCRIPTION:  Converts geographic (latitude, longitude)
	// coordinates to grid coordinates (zone, northing, easting) on the universal
	// transverse Mercator (UTM) projection. ACCURACY NOTE: Terms T4, T5, T8 & T9
	// may not be needed in applications requiring less accuracy.
	//
	// CALLING SEQUENCE:  call GP2UTM (A#, F#, SPHI#, SLAM#, IZONE, xn#, ye#, IFIXZ)
	// 99. 12수정     GP2TM(PHI#, LAM#, a#, f#, x0#, y0#, phi0#, lam0#, ok#, xn#, ye#)
	// INPUT ARGUEMENTS:
	//  Variable Name      Type  Description
	//  ------------------------------------
	//  phi#              dbl   latitude, radians 위도- 99.12 각도로 읽음
	//  lam#              dbl   longitude, radians 경도- 99.12 각도로 읽음
	//  a#                 dbl   semi-major axis of ellipsoid, meters
	//  f#                 dbl   flattening of ellipsoid
	//  izone              int   UTM zone number - 99.12 삭제
	//  ifixz              bool  Flag, = 0 compute UTM zone, = 1 use input zone - 99.12 삭제
	// 99. 12 추가
	// x0#, y0# : 원점의 좌표값
	// phi0#, lam0# : 원점의 위도, 경도
	// phi#, lam# : 변환하고자 하는 점의 위도, 경도
	// ok# : 원점의 축척계수
	//
	// OUTPUT ARGUEMENTS:
	//  Variable Name      Type  Description
	//  -------------------------------------
	//  izone              int   UTM zone number (see input arguements) - 99.12 삭제
	//  xn#                 dbl   UTM northing, meters
	//  ye#                 dbl   UTM easting, meters
	//  99.12 주) 원래는 x#가 동측, y#가 북측이었으나 우리의 관습에 따라 xn#을 북쪽으로 고침
	//
	//
	//
	// FILES/DEVICES:  none
	//
	// ---------------------------------------------------------------------------
	//Invalid_string_refer_to_original_code
	// ---------------------------------------------------------------------------
	// REVISION   :  9102.07           AUTHOR:  R. E. Ziegler
	// DESCRIPTION:  Convert original FORTRAN to Power Basic.
	// 99. 12 visual basic 으로 고침, 장찬수
	// ---------------------------------------------------------------------------
	//
	//
	// 99.12 DIMEMSION
	double slam0 = 0;
	double slam = 0;
	double sphi = 0;
	double sphi0 = 0;
	double f = 0;
	double ebs = 0;
	double b = 0;
	double degrad = 0;
	double fe = 0;
	double recf = 0;
	double es = 0;
	double tn = 0;
	double dp = 0;
	double bp = 0;
	double ap = 0;
	double cp = 0;
	double ep = 0;
	double nfn = 0;
	double tmd = 0;
	double eta = 0;
	double c = 0;
	double dLam = 0;
	double s = 0;
	double t = 0;
	double sn = 0;
	double tmd1 = 0;
	double xn1 = 0;
	double t8 = 0;
	double t6 = 0;
	double t4 = 0;
	double t2 = 0;
	double t1 = 0;
	double t3 = 0;
	double t5 = 0;
	double t7 = 0;
	double t9 = 0;

	try
	{
		//99.12
		//FE# = 500000#
		fe = y0; // 원점의 x좌표
		f = f1; // 편평도
		check(f); // 편평도가 299.1528... 로 입력 되었으면 0.003342....로 바꿈

		//ok# = 0.9996   ' 축척계수, 고정하지 않고 파라미터로 전달받음 99.12

		degrad = atan(1.0) / 45.0;
		sphi = phi * degrad; //위도를 라디안으로
		slam = lam * degrad;
		sphi0 = phi0 * degrad; //원점의 위도를 라디안으로
		slam0 = lam0 * degrad;
		//
		//    *************************************************
		//    *****   DERIVE OTHER ELLIPSOID PARAMTERS    *****
		//    *****         FROM INPUT VARIABLES          *****
		//    *****    A = SEMI-MAJOR AXIS OF ELLIPSOID   *****
		//    ***** RECF = RECIPROCAL OF FLATTENING (1/F) *****
		//    *************************************************
		//
		//
		//     ** SEMI MAJOR AXIS - B **
		recf = 1.0 / f; // 편평도 299.1528...
		b = a * (recf - 1.0) / recf;
		//
		//     ** ECCENTRICITY SQUARED **
		es = (pow(a, 2) - pow(b, 2)) / pow(a, 2);
		//
		//     ** SECOND ECCENTRICITY SQUARED **
		ebs = (pow(a, 2) - pow(b, 2)) / pow(b, 2);
		//
		//     ** TRUE MERIDIONAL DISTANCE CONSTANTS **
		tn = (a - b) / (a + b);
		ap = a * (1.0 - tn + 5.0 * (pow(tn, 2) - pow(tn, 3)) / 4.0 + 81.0 * (pow(tn, 4) - pow(tn, 5)) / 64.0);
		bp = 3.0 * a * (tn - pow(tn, 2) + 7.0 * (pow(tn, 3) - pow(tn, 4)) / 8.0 + 55.0 * pow(tn, 5) / 64.0) / 2.0;
		cp = 15.0 * a * (pow(tn, 2) - pow(tn, 3) + 3.0 * (pow(tn, 4) - pow(tn, 5)) / 4.0) / 16.0;
		dp = 35.0 * a * (pow(tn, 3) - pow(tn, 4) + 11.0 * pow(tn, 5) / 16.0) / 48.0;
		ep = 315.0 * a * (pow(tn, 4) - pow(tn, 5)) / 512.0;
		//
		//     ***** ZONE - CENTRAL MERIDIAN *****
		//
		//     *** ZONE ***
		//
		//     *** HOLD FIXED IF IFIXZ IS SET TO ONE
		// 99.12 아래 zone 계산 삭제
		//     *** DETERMINE ZONE NUMBER IF IFIXZ IS ZERO
		//    If IFIXZ = 0 Then
		//     ***
		//       IZONE = 31 + Int(SLAM# / DEGRAD# / 6#)
		//
		//         ** ZONE TRAP - AT HEMISPHERE LIMITS **
		//       If IZONE > 60 Then IZONE = 60
		//       If IZONE < 1 Then IZONE = 1
		//    End If
		//
		//     *** CENTRAL MERIDIAN ***
		//    OLAM# = (IZONE * 6 - 183) * DEGRAD#
		//
		//     *** DELTA LONGITUDE ***
		//     *** DIFFERENCE BETWEEN LONGITUDE AND CENTRAL MERIDIAN ***
		dLam = slam - slam0; // 원점에서 떨어진 경도 rad

		//
		// *** 원점에 대한 x 좌표 nfn#을 먼저 구함    99.12
		//     ** TRUE MERIDIONAL DISTANCE **

		tmd1 = fnSPHTMD(ap, bp, cp, dp, ep, sphi0);
		nfn = tmd1 * ok;

		// ****  구하는 점의 x 좌표를 구함
		//     *** OTHER COMMON TERMS ***
		s = sin(sphi);
		c = cos(sphi);
		t = s / c;
		eta = ebs * pow(c, 2);
		//
		//     ** RADIUS OF CURVATURE IN PRIME VERTICAL **
		sn = fnSPHSN(a, es, sphi);
		//
		//     ** TRUE MERIDIONAL DISTANCE **
		tmd = fnSPHTMD(ap, bp, cp, dp, ep, sphi);
		//
		//     ***** NORTHING *****
		//
		t1 = tmd * ok;
		t2 = sn * s * c * ok / 2.0;
		t3 = sn * s * pow(c, 3) * ok * (5.0 - pow(t, 2) + 9.0 * eta + 4.0 * pow(eta, 2)) / 24.0;
		//VB TO C++ CONVERTER TODO TASK: There is no native C++ equivalent to this .NET Convert class method:
		t4 = sn * s * pow(c, 5) * ok * (61.0 - 58.0 * pow(t, 2) + pow(t, 4) + 270.0 * eta - 330.0 * pow(t, 2)
			* eta + 445.0 * pow(eta, 2) + 324.0 * pow(eta, 3) - 680.0 * pow(t, 2) * pow(eta, 2) + 88.0 * pow(eta, 4) - 600.0 
			* pow(t, 2) * pow(eta, 3) - 192.0 * pow(t, 2) * pow(eta, 4)) / 720.0;
		//VB TO C++ CONVERTER TODO TASK: There is no native C++ equivalent to this .NET Convert class method:
		t5 = sn * s * pow(c, 7) * ok * (1385.0 - 3111.0 * pow(t, 2) + 543.0 * pow(t, 4) - pow(t, 6)) / 40320.0;
		//
		//     ** FALSE NORTHING **
		//    nfn# = 0#
		//    If Sgn(SPHI#) = -1 Then nfn# = 10000000#
		//
		xn1 = t1 + pow(dLam, 2) * t2 + pow(dLam, 4) * t3 + pow(dLam, 6) * t4 + pow(dLam, 8) * t5;
		xn = xn1 - nfn + x0; // 원점과의 차이를 구함 99.12


		//
		//     ***** EASTING *****
		//
		t6 = sn * c * ok;
		t7 = sn * pow(c, 3) * ok * (1.0 - pow(t, 2) + eta) / 6.0;
		//VB TO C++ CONVERTER TODO TASK: There is no native C++ equivalent to this .NET Convert class method:
		t8 = sn * pow(c, 5) * ok * (5.0 - 18.0 * pow(t, 2) + pow(t, 4) + 14.0 * eta - 58.0 * pow(t, 2) * eta + 13.0 * pow(eta, 2) + 4.0 
			* pow(eta, 3) - 64.0 * pow(t, 2) * pow(eta, 2) - 24.0 * pow(t, 2) * pow(eta, 3)) / 120.0;
		//VB TO C++ CONVERTER TODO TASK: There is no native C++ equivalent to this .NET Convert class method:
		t9 = sn * pow(c, 7) * ok * (61.0 - 479.0 * pow(t, 2) + 179.0 * pow(t, 4) - pow(t, 6)) / 5040.0;
		//
		ye = fe + dLam * t6 + pow(dLam, 3) * t7 + pow(dLam, 5) * t8 + pow(dLam, 7) * t9;
		//VB TO C++ CONVERTER TODO TASK: 'On Error GoTo' statements are not converted by VB to C++ Converter:
	}
	catch(...)
	{
		MessageBox(NULL, _T("직교좌표로 변환할 수 없는 데이터 입니다. 타원체 제원과 경위도를 확인후 다시 하십시오"), _T("Error"), MB_OK);
		xn = x0;
		ye = y0;
		//VB TO C++ CONVERTER TODO TASK: 'On Error GoTo' statements are not converted by VB to C++ Converter:
	}


}

void CStaticCalculation::TMtoGP(double xn, double ye, double a, double f1, double x0, double y0, double phi0, double lam0, double ok, double &phi, double &lam)
{
	//
	// ----------------------------------------------------------------------------
	//Invalid_string_refer_to_original_code
	//Invalid_string_refer_to_original_code
	//Invalid_string_refer_to_original_code
	//Invalid_string_refer_to_original_code
	// 한국및 일반적인 TM좌표변환에 사용될 수 있도록 고침
	// zone을 없애고, 원점의 좌표및 축척계수를 입력받아 계산함 99.12
	// 지오그룹 장찬수 561-3131
	// ----------------------------------------------------------------------------
	//
	// ----------------------------------------------------------------------------
	//Invalid_string_refer_to_original_code
	// ----------------------------------------------------------------------------
	// FUNCTIONAL DESCRIPTION: CONVERTS GRID COORDINATES (ZONE, NORTHING, EASTING ) ***
	//  TO GEOGRAPHIC COORDINATES (LATITUDE, LONGITUDE) ON THE UNIVERSAL TRANSVERSE
	//  MERCATOR (UTM) GRID.
	//
	// CALLING SEQUENCE:  call UTM2GP(A#, F#, SPHI#, SLAM#, IZONE, xn#, ye#)
	//
	// INPUT ARGUEMENTS:
	//  Variable Name      Type  Description
	// ----------------------------------------------
	//  a#                 dbl   Ellipsoid semi-major axis, meters
	// f#                 dbl   Ellipsoid flattening
	// izone              int   UTM zone  - 삭제 99.12
	// xn#                 dbl   UTM northing, meters
	// ye#                 dbl   UTM easting, meters
	//
	// 99. 12 추가
	// x0#, y0# : 원점의 좌표값
	// phi0#, lam0# : 원점의 위도, 경도
	// ok# : 원점의 축척계수

	// OUTPUT ARGUEMENTS:
	//  Variable Name      Type  Description
	//  ---------------------------------------------
	//  sphi#              dbl   Latitude, radians
	// slam#              dbl   Longitude, radians
	//
	// FILES/DEVICES: none
	// ----------------------------------------------------------------------------
	//Invalid_string_refer_to_original_code
	// ----------------------------------------------------------------------------
	// REVISION    : yymm.dd           AUTHOR: R. E. Ziegler
	// ORGANIZATION: x
	// DESCRIPTION : x
	// 99. 12 visual basic 으로 고침, 장찬수
	// ----------------------------------------------------------------------------
	//
	//99.12 DIMEMSION
	double slam0 = 0;
	double slam = 0;
	double sphi = 0;
	double sphi0 = 0;
	double f = 0;
	double ebs = 0;
	double b = 0;
	double degrad = 0;
	double fe = 0;
	double recf = 0;
	double es = 0;
	double tn = 0;
	double dp = 0;
	double bp = 0;
	double ap = 0;
	double cp = 0;
	double ep = 0;
	double nfn = 0;
	double tmd = 0;
	double eta = 0;
	double c = 0;
	double dLam = 0;
	double s = 0;
	double t = 0;
	double sn = 0;
	double tmd1 = 0;
	double xn1 = 0;
	double t16 = 0;
	double t14 = 0;
	double t12 = 0;
	double t10 = 0;
	double t11 = 0;
	double t13 = 0;
	double t15 = 0;
	double t17 = 0;
	double sr = 0;
	double de = 0;
	double ftphi = 0;
	short i = 0;

	//VB TO C++ CONVERTER TODO TASK: 'On Error GoTo' statements are not converted by VB to C++ Converter:
	try
	{
		f = f1;
		check(f);
		//
		fe = y0;
		degrad = atan(1.0) / 45.0;
		sphi0 = phi0 * degrad;
		slam0 = lam0 * degrad;

		//
		//    *************************************************
		//    *****   DERIVE OTHER ELLIPSOID PARAMTERS    *****
		//    *****         FROM INPUT VARIABLES          *****
		//    *****    A = SEMI-MAJOR AXIS OF ELLIPSOID   *****
		//    ***** RECF = RECIPROCAL OF FLATTENING (1/F) *****
		//    *************************************************
		//
		//
		//     ** SEMI MAJOR AXIS - B **
		recf = 1.0 / f;
		b = a * (recf - 1.0) / recf;
		//
		//     ** ECCENTRICITY SQUARED **
		es = (pow(a, 2) - pow(b, 2)) / pow(a, 2);
		//
		//     ** SECOND ECCENTRICITY SQUARED **
		ebs = (pow(a, 2) - pow(b, 2)) / pow(b, 2);
		//
		//     ** TRUE MERIDIONAL DISTANCE CONSTANTS **
		tn = (a - b) / (a + b);
		ap = a * (1.0 - tn + 5.0 * (pow(tn, 2) - pow(tn, 3)) / 4.0 + 81.0 * (pow(tn, 4) - pow(tn, 5)) / 64.0);
		bp = 3.0 * a * (tn - pow(tn, 2) + 7.0 * (pow(tn, 3) - pow(tn, 4)) / 8.0 + 55.0 * pow(tn, 5) / 64.0) / 2.0;
		cp = 15.0 * a * (pow(tn, 2) - pow(tn, 3) + 3.0 * (pow(tn, 4) - pow(tn, 5)) / 4.0) / 16.0;
		dp = 35.0 * a * (pow(tn, 3) - pow(tn, 4) + 11.0 * pow(tn, 5) / 16.0) / 48.0;
		ep = 315.0 * a * (pow(tn, 4) - pow(tn, 5)) / 512.0;
		//
		//     *** HEMISPHERE ADJUSTMENT TO FALSE NORTHING & POINT NORTHING ***
		//     *   NORTHERN HEMISPHERE
		//    nfn# = 0#
		//    If Sgn(xn#) < 0 Then
		//      nfn# = 10000000#
		//      xn# = Abs(xn#)
		//    End If
		//
		// *** 원점에 대한 x 좌표 nfn#을 먼저 구함    99.12
		//     ** TRUE MERIDIONAL DISTANCE **
		tmd1 = fnSPHTMD(ap, bp, cp, dp, ep, sphi0);
		nfn = tmd1 * ok;

		//     ** TRUE MERIDIONAL DISTANCE FOR FOOTPOINT LATITUDE **

		//    tmd# = (xn# - nfn#) / ok#       '99.12
		xn1 = xn + nfn - x0;
		tmd = xn1 / ok;
		//
		//     ***** FOOTPOINT LATITUDE *****
		//
		//     ** 1ST ESTIMATE **
		sr = fnSPHSR(a, es, 0);
		ftphi = tmd / sr;
		//
		//     ******************************************
		//     ** ITERATE TO OBTAIN FOOTPOINT LATITUDE **
		//
		for (i = 0; i < 5; i++)
		{
			//
			//     * COMPUTED TRUE MERIDIONAL *
			t10 = fnSPHTMD(ap, bp, cp, dp, ep, ftphi);
			//
			//     * COMPUTED RADIUS OF CURVATURE IN THE MERIDIAN *
			sr = fnSPHSR(a, es, ftphi);
			//
			//     * CORRECTED FOOTPOINT LATITUDE *
			//     * NEW FTPOINT = LAST FTPOINT +(TMDACTUAL -TMDCOMP)/RADIUS
			ftphi = ftphi + (tmd - t10) / sr;
		}
		//
		//     ******************************************
		//
		//     ** RADIUS OF CURVATURE IN THE MERIDIAN **
		sr = fnSPHSR(a, es, ftphi);
		//
		//     ** RADIUS OF CURVATURE IN PRIME VERTICAL **
		sn = fnSPHSN(a, es, ftphi);
		//
		//     ** OTHER COMMON TERMS **
		s = sin(ftphi);
		c = cos(ftphi);
		t = s / c;
		eta = ebs * pow(c, 2);
		//
		//     ** DELTA EASTING - DIFFERENCE IN EASTING **
		de = ye - fe;
		//     *******************************
		//
		//
		//     ***** LATITUDE *****
		//
		t10 = t / (2.0 * sr * sn * pow(ok, 2));
		t11 = t * (5.0 + 3.0 * pow(t, 2) + eta - 4.0 * pow(eta, 2) - 9.0 * pow(t, 2) * eta) / (24.0 * sr * pow(sn, 3) * pow(ok, 4));
		t12 = t * (61.0 + 90.0 * pow(t, 2) + 46.0 * eta + 45.0 * pow(t, 4) - 252.0 * pow(t, 2) * eta - 3.0 * pow(eta, 2)
			+ 100.0 * pow(eta, 3) - 66.0 * pow(t, 2) * pow(eta, 2) - 90.0 * pow(t, 4) * eta + 88.0 * pow(eta, 4) 
			+ 225.0 * pow(t, 4) * pow(eta, 2) + 84.0 * pow(t, 2) * pow(eta, 3) - 192.0 * pow(t, 2) * pow(eta, 4)) / (720.0 * sr * pow(sn, 5) * pow(ok, 6));
		t13 = t * (1385.0 + 3633.0 * pow(t, 2) + 4095.0 * pow(t, 4) + 1575.0 * pow(t, 6)) / (40320.0 * sr * pow(sn, 7) * pow(ok, 8));
		//
		//     ** LATITUDE **
		sphi = ftphi - pow(de, 2) * t10 + pow(de, 4) * t11 - pow(de, 6) * t12 + pow(de, 8) * t13;
		//
		//     ***** LONGITUDE *****
		//
		t14 = 1.0 / (sn * c * ok);
		t15 = (1.0 + 2.0 * pow(t, 2) + eta) / (6.0 * pow(sn, 3) * c * pow(ok, 3));
		t16 = (5.0 + 6.0 * eta + 28.0 * pow(t, 2) - 3.0 * pow(eta, 2) + 8.0 * pow(t, 2) * eta + 24.0 * pow(t, 4) - 4.0 * pow(eta, 3) + 4.0 * pow(t, 2) * pow(eta, 2) 
			+ 24.0 * pow(t, 2) * pow(eta, 3)) / (120.0 * pow(sn, 5) * c * pow(ok, 5));
		t17 = (61.0 + 662.0 * pow(t, 2) + 1320.0 * pow(t, 4) + 720.0 * pow(t, 6)) / (5040.0 * pow(sn, 7) * c * pow(ok, 7));
		//
		//     ** DIFFERENCE IN LONGITUDE **
		dLam = de * t14 - pow(de, 3) * t15 + pow(de, 5) * t16 - pow(de, 7) * t17;
		//
		//     ** CENTRAL MERIDIAN **
		//    olam# = (IZONE * 6 - 183) * DEGRAD#    ' 99.12
		//
		//     ** LONGITUDE **
		//    slam# = olam# + dlam#
		slam = slam0 + dLam; // 99.12
		// change to degree unit

		phi = sphi / degrad;
		lam = slam / degrad;
		//
		//     *** ACCURACY NOTE ***
		//     *** TERMS T12, T13, T16 & T17 MAY NOT BE NEEDED IN
		//     *** APPLICATIONS REQUIRING LESS ACCURACY
		//
	}
	catch(...)
	{
		MessageBox(NULL, _T("경위도로 변환할 수 없는 직교좌표 입니다. 타원체 제원과 좌표를 확인후 다시 하십시오"), _T("Error"), MB_OK);
		phi = phi0;
		lam = lam0;
	}

}


double CStaticCalculation::fnSPHTMD(double ap, double bp, double cp, double dp, double ep, double sphi)
{

	//     *** TRUE MERIDIONAL DISTANCE FROM LATITUDE ***
	//
	return ap * sphi - bp * sin(2 * sphi) + cp * sin(4 * sphi) - dp * sin(6 * sphi) + ep * sin(8 * sphi);

}

double CStaticCalculation::fnSPHSN(double a, double es, double sphi)
{
	//
	//     *** RADIUS OF CURVATURE IN THE PRIME VERTICAL FROM LATITUDE ***
	//
	return a / sqrt(1 - es * pow(sin(sphi), 2));

}

double CStaticCalculation::fnDENOM(double es, double sphi)
{
	//     *** RADIUS OF CURVATURE IN THE MERIDIAN FROM LATITUDE ***
	//
	return sqrt(1 - es * pow(sin(sphi), 2));

}

double CStaticCalculation::fnSPHSR(double a, double es, double sphi)
{
	//     *** RADIUS OF CURVATURE IN THE MERIDIAN FROM LATITUDE ***
	//
	return a * (1 - es) / pow(fnDENOM(es, sphi), 3);

}

void CStaticCalculation::WGPtoKTM(double phiW, double lamW, double hW, int izone, double dLam, double &xb, double &yb, double &hB)
{
	//WGS84 경위도를 한국의 직교좌표로 변환함
	//입력
	//phiW  : WGS 84의 위도
	//lamW  : WGS 84의 경도
	//hW    : WGS 84의 타원체 고
	//imode : 변환방법
	//    1 : Molodensky 법
	//    2 : Bursa 법
	//izone : 원점의 종류
	//    0: 자동
	//    1: 서부
	//    2: 중부
	//    3: 동부

	//계산
	//phiB  : BESSEL의 위도
	//lamB  : BESSEL의 경도
	//hB    : BESSEL의 타원체 고
	double phiB = 0;
	double lamB = 0;

	//WGS84 경위도를 한국의 경위도로 바꿈
	WGPtoBGP(phiW, lamW, hW, true, phiB, lamB, hB);
	//한국의 경위도를 한국의 직교좌표로 바꿈
	BGPtoKTM(phiB, lamB, izone, dLam, xb, yb);

}

void CStaticCalculation::BGPtoKTM(double phi, double lam, int izone, double dLam, double &X, double &Y)
{
	//BESSEL 경위도를 한국의 직교좌표로 변환
	//입력
	//phi, lam : 위도 및 경도
	//izone : 원점의 번호
	//        0 - 자동으로 결정
	//        1 - 서부원점 (38, 125)
	//        2 - 중부원점 (38, 127)
	//        3 - 동부원점 (38, 129)
	//dlam : 경도에 더할 값, 초단위 (보통 10.405초 = 0.0028902777 도)
	//계산
	//x, y : 직교좌표 (x : 북,   y : 동)

	
	if (izone < 1)
	{
		
		izone = 2;
		
		if (lam < 126)
		{
			izone = 1;
		}
		
		if (lam > 128)
		{
			izone = 3;
		}
	}

	// a =    6377397.155
	// f1 =  1.0 / 299.152813
	//projection Datum  투영축척계수
	// ok = 한국 1.0, UTM 0.9996
	GPtoTM(phi, lam, 6377397.155, 1.0 / 299.152813, 500000.0, 200000.0, 38.0, 123.0 + izone * 2.0 + dLam / 3600.0, 1.0, X, Y);
}

void CStaticCalculation::KTMtoWGP(double xb, double yb, double hB, int izone, double dLam, double &phiW, double &lamW, double &hW)
{
	//한국의 직교좌표를 WGS84 경위도로 변환함
	//입력
	//phiB  : BESSEL의 위도
	//lamB  : BESSEL의 경도
	//hB    : BESSEL의 타원체 고
	//izone : 원점의 종류
	//     0: 자동
	//     1: 서부
	//     2: 중부
	//     3: 동부

	//계산
	//phiW  : WGS 84의 위도
	//lamW  : WGS 84의 경도
	//hW    : WGS 84의 타원체 고
	double phiB = 0;
	double lamB = 0;

	//한국의 직교좌표를 한국의 경위도로 바꿈
	KTMtoBGP(xb, yb, izone, dLam, phiB, lamB);

	//한국의 경위도를 WGS84 경위도로 바꿈
	BGPtoWGP(phiB, lamB, hB, true, phiW, lamW, hW);

}

void CStaticCalculation::KTMtoBGP(double X, double Y, int izone, double dLam, double &phi, double &lam)
{
	//한국의 직교좌표를 BESSEL 경위도로 변환
	//입력
	//x, y : 직교좌표 (x : 북,   y : 동)
	//izone : 원점의 번호
	//        0 - 자동으로 결정
	//        1 - 서부원점 (38, 125)
	//        2 - 중부원점 (38, 127)
	//        3 - 동부원점 (38, 129)
	//dlam : 경도에 더할 값, 초단위 (보통 10.405초 = 0.0028902777 도)
	//계산
	//phi, lam : 위도 및 경도


	if (izone < 1)
	{
		izone = 1;
	}

	if (izone > 3)
	{
		izone = 3;
	}

	// a =    6377397.155
	// f1 =  1.0 / 299.152813
	//projection Datum  투영축척계수
	// ok = 한국 1.0, UTM 0.9996
	TMtoGP(X, Y, 6377397.155, 1.0 / 299.152813, 500000.0, 200000.0, 38.0, 123 + izone * 2.0 + dLam / 3600.0, 1.0, phi, lam);

}
