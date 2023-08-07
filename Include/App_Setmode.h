#ifndef _App_SetMode_H
#define _App_SetMode_H

//设置态任务
typedef enum
{
	Set_TimeFormate = 0,//设置时制
	Set_Hour ,			//设置小时
	Set_Minute ,		//设置分钟
	Set_Year ,			//设置年份
	Set_Month ,			//设置月份
	Set_Day ,			//设置天
	Set_VoiceLang ,		//设置语种
	Set_VoiceOnOff ,	//设置语音开关
	Set_Unit ,			//设置单位
	#if ParamModif
	Set_Emission ,		//设置发射率
	Set_TableNum ,		//设置黑体表格
	#endif
	Set_End 			//设置退出保存
}eSetModeTask;

extern eSetModeTask eSetTask;
extern bit F_FirstEnter_SetMode;

void App_SetMode(void);
void Time_Blink(void);

#endif
