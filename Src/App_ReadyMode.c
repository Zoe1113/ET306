/**************************************************************************
文件名称：	App_ReadyMode.c
说    明：	测量前等待就绪模式（应用层）
作    者:	Liaoy
版    本：	V1.0
芯	  片:	SN8P29XX
备    注:
修订记录：
**************************************************************************/
#include "Include.h"

eReadyModeTask eReadyTask_Sta;

bit F_FirstBroadcast = 0;	//首次开机播报clean语音

/*************** 关于本程序的说明 *******************
修改前请仔细阅读！！！
1、错误讯息规则：
Lo/HI/ER1/ER3/ER4：必须等待5s时间到，并更新ntc后，才会显示———，既可以关机、也可以进入记忆，也可以切换模式；
Er2：自更新，当错误消失后，无需等待5s，立即更新ntc后，才显示———，同时无法进入记忆模式，只能关机，也无法切换模式，同时也无法响应测量出Er1；
ER6：自更新，耳套拔出立即会恢复，无需等待5s，立即更新ntc后，才显示———，同时无法进入记忆模式，只能关机和切换模式，同时也无法响应测量出Er1；
正常测量结束（有温度显示）：汇编是测量结束立即采集ntc，5s完成后不会返回重新采集ntc，已修改成必须返回采集ntc，对临床无实质影响；
2、错误产生时机：
LO/HI/ER3/ER4发生在测量中，ER1/ER2/ER6发生在ready时，所以ER1/ER2/ER6时会刷新覆盖LO/HI/ER3/ER4，而ER2全显最高，其次ER6，再次ER1，最后LO/HI/ER3/ER4
3、错误讯息优先级：
Er2>Er6>Er1>Lo=Hi=Er3=Er4，这些错误可能会同时产生，但同时只会显示优先权高的错误，故可以用枚举替代
建议任何错误产生时都将上一个错误标志位清0，但本程序从长远考虑，不做枚举替代，防止出现错误同时产生，同时需要显示的情况---已修改都清0，因为ET不存在同时显示的情况
4、耳温模式：只采集一次ntc后，实时采集tp，其他模式均为实时采集ntc；
5、由于错误显示也可以进入记忆态，请特别注意第4点的通道切换；
6、尤其注意该程序这几个状态的跳转逻辑，修改程序必须测试该逻辑！
**************************************************/


/*************************************************
无间隔的改法：
1、Er1/Er3/Er4均取消，lo和hi不刷屏，注意说明书修改；
2、不再默认亮绿灯；
3、这种无间隔程序语音不合适！
*************************************************/

void App_ReadyMode(void)
{
	switch( eReadyTask_Sta )
	{
		static uint8 Far_Count=0;			//距离过远计时
		//初始化
		case Ready_Init:
  			Clr_Disp();
			Disp_Ready();	//首次开机必须显示_ _._
			Disp_Unit();	//显示单位
			HalKey_KeyClr();	//清除所有按键信息
			F_ReadyOk = 0;		//置未准备好标志位
			F_Disp_Ready = 0;	//置不刷新_ _._标志位
			g_50ms_Count = DispTime_Init;	//循环显示时间、日期、ntc计时器赋初值

			if( eTestmode_num != Insptectmode )
			{
				F_DispNtc_Time_Date_En = 1;		//使能显示环温、日期、时间
			}

			Far_Count = 0;
			#if Func_Ble
				F_Ble_En = Enable;		//开启蓝牙
			#endif

			eReadyTask_Sta = Ready_WaitReady;
			break;

		//等待就绪状态更新显示
		case Ready_WaitReady:
			//判断是否更新显示
			if( F_Disp_Ready )
			{
				Disp_Ready();
				F_Disp_Ready = 0;							//显示_ _._清0，以便发生错误重新等待5s						//设置自动关机时间
			}
			Disp_Unit();									//显示单位
			
			// if( !F_MemoryMode )								//不在记忆模式
			// 	Disp_ModeSign();							//显示模式符号

			eReadyTask_Sta = Ready_ReadyOk;					//当准备好，才可以跳到Ready_ReadyOk
			break;

		//已就绪状态
		case Ready_ReadyOk:
			F_ReadyOk = 1;									//置已准备好标志位
			break;

		//距离检测子任务
		case Ready_DistanceCheck:
			App_TestModeInit();								//初始化 防止出现第一次测量数据不对
			#if Distence_En==1								//带距离功能
				if(eTestmode_num == Foreheadmode)		
				{
					if( LTR553_Disval_back() > g_Distance )	//测量距离
					{
						eMain_Task = Task_Testingmode;			//进入测量模式
						LTR553_DisInit();							//关闭IIC
						Disp_Unit();
						Far_Count = 0;
					}
					else
					{
						if( Far_Count<50 )
							Far_Count++;
						else
						{
							Disp_ModeSign();
							Disp_Dis_err(5); 						//超出范围直接显示ER5
						}
						lcd_unit_c_clr();
						lcd_unit_f_clr();				
					}				
				}
				else
				{
					eMain_Task = Task_Testingmode;			//进入测量模式
					Disp_Unit();
					LTR553_DisInit();							//关闭IIC
				}	
			#else				//不带距离功能
				eMain_Task = Task_Testingmode;			//进入测量模式
			#endif	
								 
			break;

		default:
			break;
	}

	//有错误跳转到报错模式； 
	if( uErrFlag.g_ErrFlag )
	{
		eMain_Task = Task_Errmode;
	}
}
