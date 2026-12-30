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
	App_ReadyModeTKeyProcess();
	App_ReadyModeOKeyProcess();
	App_ReadyModeMKeyProcess();
    Disp_Unit();	//显示单位
	Disp_VoiceSign();
    Disp_ModeSign();	//显示模式符号
	Cal_Inspect_Detect();                  //绑定检测模式、校准模式判断
	switch( eReadyTask_Sta )
	{
		static uint8 Far_Count=0;			//距离过远计时
		//初始化
		case Ready_Init:
			HalKey_KeyClr();	//清除所有按键信息
			Far_Count = 0;
            g_50ms_Count = DispTime_Init;	//循环显示时间、日期、ntc计时器赋初值
            Disp_Time_Date_Ambient();
			eReadyTask_Sta = Ready_Refresh;
			break;

		case Ready_Refresh:     //需要跟新时的显示
            Clr_Disp888();
			Disp_Ready();	//首次开机必须显示_ _._
            eReadyTask_Sta = Ready_WaitReady;
            break;

		case Ready_NoRefresh:     //不需要跟新时的显示
            eReadyTask_Sta = Ready_WaitReady;
            break;

		//等待就绪状态更新显示
		case Ready_WaitReady:
            Auto_TurnOff_Time_Sel();
			eReadyTask_Sta = Ready_ReadyOk;					//当准备好，才可以跳到Ready_ReadyOk
#if Have_Ntc_Fun
			if( eTestmode_num == Airmode )
				eReadyTask_Sta = Ready_DisAir;
#endif
			break;

#if Have_Ntc_Fun
		case Ready_DisAir:
			uStaFlag.bits.Fever = 0;
			F_Mem_FirstEnter = 0;
			if( !uErrFlag.bits.Er2 )
				Disp_Temp(1, 0, uSetFlag.bits.Unit, Temp_Resolution_Adjust(CToF(g_NtcStep)));
			break;
#endif
				//已就绪状态
		case Ready_ReadyOk:
            uStaFlag.bits.Fever = 0;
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

		case Ready_DisEr2:
            Er2_Display_Sound(RUN);       //Er1的声音和显示
        	break;

		default:
			break;
	}
}


/**************************************************************************
函数名称：	void Er2_Display_Sound(bit cmd)
函数功能：	Er2错误的蜂鸣和显示
输入参数：	cmd->   0：运行蜂鸣和等待恢复   1：复位Er2错误
输出参数：	无
返回值  ：	无
占用空间：	TBD
**************************************************************************/
void Er2_Display_Sound(bit cmd)
{
    static uint8 Er2_First_Enter = 0;      //注意该标志需要在关机时清零，否则在报Er2时关机，开机后第一次出现Er2时没有蜂鸣。
    if(cmd == RESET)
    {
        Er2_First_Enter = 0;             //提前退出函数，防止在清零该标志位时会蜂鸣。
        goto END;                         //使用跳转语句跳到函数末尾，复位程序时蜂鸣
    }
    Disp_ErrMsg();		//显示错误代码
    if(Er2_First_Enter == 0)
    {
        Er2_First_Enter = 1;
        Auto_TurnOff_Time_Sel();
        /*********************************************************************************************************
        *加上这个是因为开机全显后需要清屏，Er2是10ms检测。时间、蓝牙是50ms刷新。Er2会比时间刷新先发生
        *不加上这些的话就会导致开机显示Er2的时候时间、蓝牙、电池符号的显示滞后
        *********************************************************************************************************/
        lcd_mem_clr();
		if(eTestmode_num != Insptectmode)
		{
	        // #if Func_Ble
	        //     lcd_ble_en();         //开启蓝牙
	        // #endif
	        LVD_Display();
            g_50ms_Count = DispTime_Init;	//循环显示时间、日期、ntc计时器赋初值
	        Disp_Time_Date_Ambient();
		}
        /******************************************************************************************************/
        if( uSetFlag.bits.VoiceEnable == 1 )
        {
			#if Have_Voice_Func
				PlayStatueParam(2 , 0 , 0);
				g_DiDo = uErrFlag.g_ErrFlag;
				PlayStatueParam(1 , Play_Errmsg,0);
			#else
				BZ_Beep125();
				BZ_Beep125();
				BZ_Beep125();
				BZ_Beep125();
			#endif
        }
    }
    else
    {
        if(uErrFlag.bits.Er2 == 0)
        {
            Er2_First_Enter = 0;
            if( uSetFlag.bits.VoiceEnable )	//如果开了声音
            {
                #if Have_Voice_Func
                    PlayStatueParam(2 , 0 , 0);
                    PlayStatueParam(1 , Play_Di,0);
                #else
                    BZ_Beep50();
                    BZ_Beep50();		//蜂鸣2声
                #endif								
            }
            eReadyTask_Sta = Ready_Refresh;         //Er2恢复，更新显示
        }
    }
END: ;        //跳转到此处。结束程序
}