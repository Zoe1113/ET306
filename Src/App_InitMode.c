/**************************************************************************
文件名称：	App_InitMode.c
说    明：	待机模式（应用层）
作    者:	Liaoy
版    本：	V1.0
芯	  片:	SN8P29XX
备    注:
修订记录：
**************************************************************************/
#include "Include.h"

eInitModeTask eInitTask_Sta;

void App_InitMode(void)
{
	switch( eInitTask_Sta )
	{
		//初始化设置
		case Init_Set:
			LVD_Init();		//低电压设置
			Drv_Adc_Init();	//AD设置
			Drv_Adc_Channel_Set(ACM_ACM);
			Delay1ms(5);

			#if Func_debug
				Drv_UartTX_Init();
			#endif

			//默认跳到下个状态
			eInitTask_Sta = Init_Disp;

			//EEPROM参数校验(如果校验和识别码都错则初始化数据，如果仅校验和错误则报错)
			//EEPROM参数校验(Er1无法启动语音播报，因为语种可能未读出)
			Param_Check();
			if( uErrFlag.bits.Er1 )
			{
				if( uStaFlag.bits.Identify )
				{
					Param_Init();
					Param_Check();
					if( uErrFlag.bits.Er1 )
					{
						Clr_Disp();
						Disp_ErrMsg();	//显示错误信息
						Auto_TurnOff_Time_Sel();	//关机时间选择
						eInitTask_Sta = Init_Err;
					}
				}
				else
				{
					Clr_Disp();
					Disp_ErrMsg();	//显示错误信息
					Auto_TurnOff_Time_Sel();	//关机时间选择
					eInitTask_Sta = Init_Err;
				}
			}
			break;

		//全显蜂鸣，并读取参数（实测500ms）
		case Init_Disp:
			//低电压检测
			LVD_Chk();
			if( uStaFlag.bits.LowBat )
			{
				Clr_Disp();
				Disp_LowBat();	//显示低电压符号
				Auto_TurnOff_Time_Sel();	//关机时间选择
				eInitTask_Sta = Init_Err;
				#if Have_Voice_Func
					PlayStatueParam(2 , 0 , 0);
                    PlayStatueParam(1 , Play_Lowbat,0);
					// eAMK_PlayStatus = Play_Lowbat;
				#endif
			}
			else
			{
				Disp_All();
				F_LED_Enable = Enable;	//开启背光

				#if Have_Voice_Func
					PlayStatueParam(2 , 0 , 0);
	                PlayStatueParam(1 , Play_Di,0);
					// eAMK_PlayStatus = Play_Di;
				#else
					BZ_Beep125();
				#endif

				//默认跳到下个状态
				eInitTask_Sta = Init_ADDoff;
			}
			break;

		//采集Adc的Doff值
		case Init_ADDoff:
			//Adc Doff采集，14笔*0.016ms=224ms(采14，丢4，去最大最小，求8平均)，实测300ms
			if( Get_Adc_Avg() )
			{
				g_AdcDoff = g_AdcSum;
				Drv_PGA_Init(Adc_PGA_Gain);
				Drv_Adc_Channel_Set(ACM_ACM);
				eInitTask_Sta = Init_OpDoff;
			}
			break;

		//采集PGA的Doff值
		case Init_OpDoff:
			//Adc offset采集，14笔*0.016ms=224ms(采14，丢4，去最大最小，求8平均)，实测300ms
			if( Get_Adc_Avg() )
			{
				g_OpDoff = g_AdcSum;
				// Drv_Adc_Offset_Set( Offset_25 );
				// eInitTask_Sta = Init_OpOffsetDoff;
				F_Enter_Get_Ntc = 0;	//使能ntc采集
				eInitTask_Sta = Init_Ntc;
			}
			break;


		//采集thermistor温度
		case Init_Ntc:
			//计算ntc，保证环温可以显示，224*2=448ms（实测700ms）
			if( Get_Ntc_Count() )
			{
				Ntc_Caculate();
				NtcTable_Check();
				if( !uErrFlag.bits.Er2 )	//此处错误不做处理
				{
					NtcTable_Find();
				}
				eInitTask_Sta = Init_Wait;
			}
			break;

		//错误处理
		case Init_Err:
			//等待关机
			if ( uKeyPress.bits.OKeyPress & uKeyRelease.bits.OKeyRelease )
			{
				eInitTask_Sta = Init_Set;	//将当前状态设置为初始状态
				eMain_Task = Task_Sleepmode;
			}
			break;

		//1.5s全显背光等待
		case Init_Wait:
			if( !F_LED_Enable )
				eInitTask_Sta = Init_Key;
			break;

		//按键判断
		case Init_Key:
			//是否长按3s？（设置全显的机型适用）
			if( uKeyPress.bits.OKeyPress )
			{
				//必须等待on键释放才退出判断,否则进入ready会立刻关机
				if( uKeyRelease.bits.OKeyRelease )
				{
					eInitTask_Sta = Init_End;
				}
				//优先判断测量键是否抬起后又长按进入生产检验模式
				if( uKeyHold.bits.TKeyHold &&  uKeyRelease.bits.TKeyRelease )
				{
					Clr_Disp();
					Disp_BadFace();
					Clr_All_Memory();
					uSetFlag.bits.Unit = Unit_C;	//进入检验态默认C
					eTestmode_num = Insptectmode;	//非任务切换，仅改变测量模式而已
				}
				if( uKeyHold.bits.OKeyHold && !uKeyPress.bits.TKeyPress )
				{
					eInitTask_Sta = Init_Set;
					eMain_Task = Task_Setmode;
				}
				#if Distence_En
					//判断模式键是否抬起后又长按进入距离校准模式
					if( uKeyHold.bits.MKeyHold &&  uKeyRelease.bits.MKeyRelease )
					{
						Clr_Disp();
						Disp_JLI();							//清除显示
						Cail_Dis_Set();
						eMain_Task = Task_Calimode;
					}
				#endif	
			}
			else
			{
				eInitTask_Sta = Init_End;
			}
			break;

		//初始化任务结束，还原当前任务为初始状态
		case Init_End:
			LTR553_Init();
			LTR553_Disval_back();
			LTR553_DisInit();
			I2C_Disable();
			HalKey_KeyClr();	//清除所有按键信息
			eInitTask_Sta = Init_Set;		//任务切换必须将当前任务状态设定为初始状态
			eMain_Task = Task_ReadyMode;	//切换到下一个任务
			eReadyTask_Sta = Ready_Init;
			break;

		//默认保留
		default:
			break;
	}
}