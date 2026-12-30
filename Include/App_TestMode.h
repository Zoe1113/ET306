#ifndef _App_TestMode_H
#define _App_TestMode_H

//测量模式
typedef enum
{
	Earmode = 0,	//耳温模式
	Foreheadmode,	//额温模式
	Objectmode,		//物温模式
	Blackbodymode,	//黑体模式
	Insptectmode,	//生产检验模式
#if Have_Ntc_Fun
	Airmode			//环温模式
#endif
}eTestmode;

extern eTestmode eTestmode_num;


void App_TestingMode(void);
void App_TestModeInit(void);

#endif