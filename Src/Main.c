/**************************************************************************
文件名称：	ET06_2988_SJ224_V1.4_20200523.c
说    明：	三色背光、无语音、无环温、内置低电压检测、单位焊接选择、非接触、1s长按保持
程序编码：	224
版    本：	V1.4
适用 PCB:	ET06 PCB(B)
芯	  片:	SN8P2988
作    者:	Liaoy
修订记录：
1、在ET215-2988-242-V1.0-20190821基础上修改成ET06首份程序；
2、在252生产224程序，廖彦20191220
V1.1：
修正物温低于0度永远显示0.0的bug
修正测量间隔改成3s语音测量值播报不全的bug
修正人体模式测出发烧立即切到物温也会播报发烧声音的bug
EPROM Check Sum   : 32484 [0x7EE4] 
Security Check Sum: 40846 [0x9F8E] 
V1.2:
调整人体修正
EPROM Check Sum   : 31679 [0x7BBF] 
Security Check Sum: 40659 [0x9ED3] 
v1.3:
调整人体修正
V1.4：
调整人体修正，廖彦20200523
EPROM Check Sum   : 36781 [0x8FAD] 
Security Check Sum: 47422 [0xB93E] 
**************************************************************************/
#include "Include.h"

uint8 Text_Readyok;			//准备进入测量模式
extern uint8 Ble_Waittostart;      //等待重连的延时
uint16 distance_get;

//主程序
void main(void)
{
	//系统时钟设定
 	OSCM = 0x00;		//开启内置IHRC=8M，外置低速晶振32768，Fcpu=Normal mode
	Delay50us(100);

	//部分参数设置，如年月日时分秒
	g_Hour = 0;
	g_Minute = 0;
	g_Day = 1;
	g_Month = 1;
	g_Year = Default_Year;
	g_Second = 0;
	uSetFlag.bits.TimeFormat = TimeFormat_24H;	//默认24小时制
	uSetFlag.bits.Unit = Unit_C;	//默认C单位
	uSetFlag.bits.Unit_Change = Unit_Change_En;	//默认单位可切换
	uSetFlag.bits.VoiceEnable = Enable;	//默认开启语音
	uSetFlag.bits.BleEnable = Enable;

	GPIO_Init();//IO口设置
	Lcd_Init();	//Lcd设置
	CF_Check();	//单位状态确认

	//上电是否进入设置态
	#if Electricity_poweroff == 0
		eMain_Task = Task_Setmode;
	#else
		eMain_Task = Task_Sleepmode;
		eSleepTask_Sta = Sleep_waitkey;
	#endif 

	eTestmode_num = Foreheadmode;	//默认额温模式

	//低电压检测
	//低电压检测
	#if Second_LVD == 1
		LBT_Chk();
	#else
		LVD_Init();
		LVD_Chk();
	#endif
	if( uStaFlag.bits.LowBat )
	{
		Clr_Disp();
		lcd_bat_en();
		eMain_Task = Task_InitMode;
		eInitTask_Sta = Init_Err;

		eSleepTask_Sta = Sleep_false;
	}
	//EEPROM参数校验(如果校验和识别码都错则初始化数据，如果仅校验和错误则报错)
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
				Disp_ErrMsg();	//显示错误信息(此处设计为如果初始化成功，则不会显示错误信息，如果依然Er1则报错)
				while ( Port_On );
				eMain_Task = Task_Sleepmode;
			}
		}
		else
		{
			Clr_Disp();
			Disp_ErrMsg();	//显示错误信息
			while ( Port_On )
			{
				if( !Port_Debug && !Port_Cal )
				{
					Param_Init();
					Disp_PAS();
				}
			}
			eMain_Task = Task_Sleepmode;
		}
	}

	#if Have_Voice_Func
		#if Voice_Lang
			g_LLCode = lang_En;
		#else
			g_LLCode = lang_Ch;
		#endif
	#endif

	Port_Power = 1;//上电语音不响，关闭语音供电，防止上电时会响；

	TC1Init();	//TC1设置（10ms）
	T0Init();	//开启RTC中断
	FGIE = 1;	//使能总中断等
	// LTR553_Init();

	// 重新设置关机时间
	Auto_TurnOff_Time_Sel();	//关机时间选择
	// 初始化按键信息
	HalKey_Set_KeyMode(Func_Long, &sOnKey);		//开机键设为长按
	HalKey_Set_KeyMode(Func_Short_Long, &sTestKey);	//测量键设为短长按
	HalKey_Set_KeyMode(Func_Short_Long, &sModeKey);	//模式键为短长按

	// 绑定检测，因为修改上电进入模式的原因，移到此处；
	Cal_Inspect_Detect();

	while(1)
	{
		//10ms基本定时器
		if(F_10ms)
		{
			F_10ms=0;
			Time_Creat_20ms_50ms();
			if (eMain_Task == Task_Memorymode ||eMain_Task == Task_ReadyMode)
			{
				Cal_Inspect_Detect();	//绑定检测模式、校准模式判断
			}
		}

		//20ms任务轮询
		if(F_20ms)
		{
			F_20ms = 0;

			//扫描按键状态
			HalKey_KeyScan();

			//具体按键处理
			App_KeyProcess();

			//三色背光
			if( F_LED_Enable )
				Light_RGB();

			if( eMain_Task == Task_ReadyMode )
			{
				//3s背光倒计时
				Led_CountDown_3s();
			}

			//自动关机
			if (eMain_Task == Task_ReadyMode || eMain_Task == Task_Setmode || eMain_Task == Task_InitMode || eMain_Task == Task_Unitmode)
				Auto_TurnOff();
		}

		//50ms更新显示时间
 		if(F_50ms)
		{
			F_50ms = 0;

			//开机全显外都可以使能日期、时间、环温循环显示
			if( F_DispNtc_Time_Date_En )
				Disp_Time_Date_Ambient();

			//额温滚屏
			if(F_Disp_Dash)
				Disp_Dash();

			//蓝牙超时计数器
			#if Func_Ble
				g_ble_ack_timeout ++;
			#endif
		}

		//500ms更新显示
 		if(F_500ms)
		{
			F_500ms = 0;

			//系统时间更新
			Update_SysTime();

			//开机全显外都可以使能闪烁
			if( F_DispNtc_Time_Date_En && eMain_Task != Task_BondTestmode && eMain_Task != Task_Sleepmode && eMain_Task != Task_Calimode)
			{
				Disp_Colon();
			}

			#if Func_Ble
				//蓝牙超时时间累加
				g_ble_timeout ++;
				//蓝牙标志闪烁
				if( F_Ble_Blink && F_Ble_En && eMain_Task != Task_BondTestmode && eMain_Task != Task_Sleepmode && eMain_Task != Task_Calimode )		//蓝牙连接，常亮
					lcd_ble_xor();
				if( Ble_TimeoutErr==eBle_Sta )    	//如果在断线状态，长时间拉低
				{
					Ble_Waittostart++;			  	//蓝牙断电时间累加
				}				
			#endif

			#if Second_LVD == 1
				/*低电压显示*/
				/*初始化时不进行低电压符号操作*/
				if( eMain_Task == Task_InitMode || eMain_Task == Task_BondTestmode || eMain_Task == Task_Calimode)
				{
				}
				/*设置和关机时不显示低电压符号*/
				else if( eMain_Task == Task_Setmode || eMain_Task == Task_Sleepmode || eMain_Task == Task_Unitmode || eMain_Task == Task_ParamModifymode )
				{
					lcd_bat_clr();
					lcd_bat_full_clr();
				}
				else
				{
					/*如果电压高于2.7v*/
					if(uStaFlag.bits.MidBat != 1 && uStaFlag.bits.LowBat != 1 )
					{
						/*显示电压符号*/
						lcd_bat_full_en();
						lcd_bat_en();
					}
					/*如果电压高于2.6v，但是低于2.7v*/
					else if(uStaFlag.bits.LowBat != 1 && uStaFlag.bits.MidBat == 1)
					{
						/*低电压符号闪烁*/
						lcd_bat_xor();
						lcd_bat_full_clr();
					}
				}
			#endif
		}

		//仅用户模式的耳温、额温、物温启用蓝牙传输，其他均不启动蓝牙传输
		#if Func_Ble
			if( uSetFlag.bits.BleEnable == Enable )
			{
				if( eMain_Task != Task_BondTestmode && ( eTestmode_num == Foreheadmode || eTestmode_num == Objectmode ) )
					App_BleMode();
			}
		#endif

		#if Have_Voice_Func
			if( uSetFlag.bits.VoiceEnable )
				App_PlayVoice3();
		#endif
		
		//主任务(10ms轮询，因为ADC基本是16ms，不可以20ms）
		if( F_10ms_task )
		{
			F_10ms_task = 0;

			switch(eMain_Task)
			{
				//开机初始化状态（即全显前的流程）
				case Task_InitMode:
					App_InitMode();
					break;

				//全显后测量前这一阶段等待就绪状态
				case Task_ReadyMode:
					App_ReadyMode();
					break;

				//测量模式任务（里面细分耳温、额温、物温、生产、黑体）
				case Task_Testingmode:
					App_TestingMode();
					break;

				//单位切换模式任务
				case Task_Unitmode:
					App_SetMode();
					break;

				//设置模式任务
				case Task_Setmode:
					App_SetMode();
					break;

				//校准模式任务
				case Task_Calimode:
					App_CaliMode();
					break;
				
				//校准模式任务
				case Task_Discali:
					App_Discali();
					break;

				//绑定模式任务
				case Task_BondTestmode:
					App_BondTestMode();
					break;

				#if ParamModif
				//参数调整模式任务
				case Task_ParamModifymode:
					App_SetMode();
					break;
				#endif

				//关机模式任务
				case Task_Sleepmode:
					App_Sleep();
					break;

				//标配保留
				default:
					break;
			}
		}
	}
}
