#ifndef _App_ReadyMode_H
#define _App_ReadyMode_H


//测量前等待就绪模式任务
typedef enum
{
	Ready_Init = 0,
	Ready_ReadyOk ,		//就绪处理子任务
    Ready_Refresh,      //更新显示
    Ready_NoRefresh,    //不需要更新显示
	Ready_WaitReady ,	//等待就绪处理子任务
    Ready_DistanceCheck,
    Ready_DisEr2,       //显示Er1
#if Have_Ntc_Fun
    Ready_DisAir,       //显示环温
#endif
}eReadyModeTask;

extern eReadyModeTask eReadyTask_Sta;


void App_ReadyMode(void);
void Er2_Display_Sound(bit cmd);
#endif
