/**************************************************************************
文件名称：	App_SetMode.c
说    明：	设置模式（应用层）
作    者:	Liaoy
版    本：	V1.0
芯	  片:	SN8P29XX
备    注:
修订记录：
**************************************************************************/
#include "Include.h"

#define left 0
#define right 1

uint8 g_Blink;	//消隐
uint8 g_Blink_count;	//消隐时间(10ms时间基准)

eSetModeTask eSetTask;

bit F_UpdateValue;		//更新设置值
bit F_UpdateMenu;		//更新设置项
bit F_FirstEnter_SetMode;	//首次进入设置态

void App_SetMode(void)
{
	static uint8 L_MaxDay;
	uint8 L_Buf;

	//第一次进入必须刷新，原RatioModify和unit模式合并到设置态
	//单位切换能否合并关键在于按键的功能是否一样
	if( !F_FirstEnter_SetMode )
	{
		F_FirstEnter_SetMode = 1;
		F_UpdateMenu = 1;	//首次需显示
		g_Blink_count = 0;

		//初始化开机键为短按
 		HalKey_Set_KeyMode(Func_Short, &sOnKey);
		//初始化测量键为加速按
 		HalKey_Set_KeyMode(Func_Short_Continue, &sTestKey);
		Auto_TurnOff_Time_Sel();	//按下关机时间清0

		/*** 请特别注意不同型号此处设定 ***/
		// HalKey_KeyClr();	//清除所有按键信息
		// //保证首次设置键长按不快进
		// uKeyRelease.bits.TKeyRelease = 1;
		//保证首次开机键长按不切换（开机长按进设置态适用）
		uKeyPress.bits.OKeyPress = 0;
		/*******************************/

		//上电复位由于未使能，故无法播报（设计就是无法播报）
		#if Have_Voice_Func
			if( uSetFlag.bits.VoiceEnable && eMain_Task != Task_Unitmode)
			{
				PlayStatueParam(2 , 0 , 0);
				PlayStatueParam(1 , Play_Stop,0);
				PlayStatueParam(1 , Play_Di,0);
			}
		#endif

		if( eMain_Task == Task_Unitmode )
		{
			eSetTask = Set_Unit;
		}
		#if ParamModif
		else if( eMain_Task == Task_ParamModifymode )
		{
			#if ET_FT !=1                               //额温，发射率不可调
                eSetTask = Set_Emission;
            #endif
			    eSetTask = Set_TableNum;                //黑体表格
		}
		#endif
		else
		{
			eSetTask = Set_TimeFormate;
		}

		//绑定检测判断，放这里的作用(只允许绑定厂在设置态进入，逼员工必须开机全显后进入)
		// Cal_Inspect_Detect();
	}
	

	//开机键按下并抬起后才触发切换设置项并更新显示(ET05/ETH)
	if( uKeyPress.bits.OKeyPress )
	{
		uKeyPress.bits.OKeyPress = 0;
		F_UpdateMenu = 1;
		eSetTask ++;
		Auto_TurnOff_Time_Sel(); //自动关机时间选择
		//注意不同模式结束任务号不同
		if (eMain_Task == Task_Unitmode)
		{
			if (eSetTask > Set_Unit)
				eSetTask = Set_End;
		}
		else if (eMain_Task == Task_Setmode)
		{
            /*****  判断当前月的最大值  ****/
			L_MaxDay = MonthTable[g_Month-1];
			if( g_Month == 2)
			{
				if( LeapYear_Judge(g_Year) )
					L_MaxDay ++;	//闰年2月份加1天
			}
			if( g_Day > L_MaxDay )
				g_Day = L_MaxDay;
			#if Have_VoiceLang_Change
				if (eSetTask > Set_VoiceOnOff)	
					eSetTask = Set_End;
			#else
				//删除设置界面对语种的设置
				if (eSetTask == Set_Unit)	
					eSetTask = Set_End;

				if (eSetTask == Set_VoiceLang)	
					eSetTask = Set_VoiceOnOff;
			#endif
		}
		else
		{
			#if ParamModif
			if (eSetTask > Set_TableNum)
				eSetTask = Set_End;
			#endif
		}
	}

	if( uKeyPress.bits.TKeyPress )
	{
		uKeyRelease.bits.TKeyRelease = 0;
		Auto_TurnOff_Time_Sel();	//按下关机时间清0
	}

	//测量键按下则立即触发累加并更新显示（ET06）
	if( !uKeyRelease.bits.TKeyRelease )
	{
		if( uKeyPress.bits.TKeyPress )
		{
			uKeyPress.bits.TKeyPress = 0;
			F_UpdateValue = 1;
		}

		if( uKeyHold.bits.TKeyHold )
		{
			F_UpdateValue = 1;
			uKeyHold.bits.TKeyHold = 0;
		}
	}

	//当前设置项处理(短按递增/长按快进递增)
	if( F_UpdateValue )
	{
		F_UpdateValue = 0;
		F_UpdateMenu = 1;		//修改参数后必须立刻更新显示
		switch( eSetTask )
		{
			//时制
			case Set_TimeFormate:
				uSetFlag.bits.TimeFormat = ~uSetFlag.bits.TimeFormat;
				break;

  			//时
			case Set_Hour:
				g_Hour ++;
				if( g_Hour > 23 )
					g_Hour = 0;
				break;

  			//分
			case Set_Minute:
				g_Minute ++;
				if( g_Minute > 59 )
					g_Minute = 0;
				break;

  			//年
			case Set_Year:
				g_Year ++;
				if( g_Year > 2099 )
					g_Year = Default_Year;
				//判定日是否要更新
				L_MaxDay = MonthTable[g_Month-1];
				if( g_Day > L_MaxDay )
					g_Day = L_MaxDay;
				break;

  			//月
			case Set_Month:
				g_Month ++;
				if( g_Month > 12 )
					g_Month = 1;

                L_MaxDay = MonthTable[g_Month-1];
				if( g_Month == 2)
				{
					if( LeapYear_Judge(g_Year) )
						L_MaxDay ++;	//闰年2月份加1天
				}
				if( g_Day > L_MaxDay )
				{
					g_Day = L_MaxDay;
					Disp_Time(0,uSetFlag.bits.TimeFormat,g_Month,g_Day);
				}
				break;

   			//日
			case Set_Day:
				g_Day ++;
				if( g_Day > L_MaxDay )
					g_Day = 1;
				break;

  			//语种
			#if Have_Voice_Func
			case Set_VoiceLang:
				if( g_LLCode == lang_En)
					g_LLCode = lang_Ch;
				else
					g_LLCode = lang_En;
				break;

  			//语音开关
			case Set_VoiceOnOff:
				uSetFlag.bits.VoiceEnable = ~uSetFlag.bits.VoiceEnable;
				break;
			#endif

  			//单位
			case Set_Unit:
				uSetFlag.bits.Unit = ~uSetFlag.bits.Unit;
				break;
			#if ParamModif
            #if ET_FT !=1
  			//发射率
			case Set_Emission:
				// g_Emission ++;
				// if( g_Emission > 100 )
				// 	g_Emission = 96;
				break;
            #endif

 			//表格选项
			case Set_TableNum:
				uStaFlag.bits.TableNum = ~uStaFlag.bits.TableNum;
				break;
			#endif

  			//关机
			default:
				break;
		}
	}

	//设置项切换处理(更新显示)
	if( F_UpdateMenu )
	{
		F_UpdateMenu = 0;
		switch( eSetTask )
		{
			//时制
			case Set_TimeFormate:
				if( uSetFlag.bits.TimeFormat )
					Disp_12H();
				else
					Disp_24H();
				break;

  			//时
			case Set_Hour:
				Disp_Time(1,uSetFlag.bits.TimeFormat,g_Hour,g_Minute);
				g_Blink = left;		//左消隐
				break;

  			//分
			case Set_Minute:
				Disp_Time(1,uSetFlag.bits.TimeFormat,g_Hour,g_Minute);
				g_Blink = right;	//右消隐
				break;

  			//年
			case Set_Year:
				Disp_Year(g_Year);
				g_Blink = right;	//右消隐
				break;

  			//月
			case Set_Month:
				Disp_Time(0,uSetFlag.bits.TimeFormat,g_Month,g_Day);
				g_Blink = left;		//左消隐
				break;

   			//日
			case Set_Day:
				Disp_Time(0,uSetFlag.bits.TimeFormat,g_Month,g_Day);
				g_Blink = right;	//右消隐
				break;

  			//语种
			#if Have_Voice_Func
			case Set_VoiceLang:
				if( g_LLCode == lang_En)
					Disp_En();
				else
					Disp_Ch();
				lcd_voice_en();
				lcd_voice_volumn_en();
				break;

  			//语音开关
			case Set_VoiceOnOff:
				if( uSetFlag.bits.VoiceEnable )
				{
					Disp_On();
					lcd_voice_en();
					lcd_voice_volumn_en();
					AM5BA_SPI_Init();
					AM5BA_Power_Enable();
					PlayStatueParam(1 , Play_VolumeMax,0);
                    PlayStatueParam(1 , Play_Di,0);
				}
				else
				{
					Disp_OFF();
					lcd_voice_en();
				}
				break;
			#endif

  			//单位
			case Set_Unit:
				Disp_Unit();
				break;

			#if ParamModif
  			//发射率
            #if ET_FT !=1
			case Set_Emission:
				Clr_Disp();
				Disp_Temp(0,0,0, (uint16)100*10);
				break;
            #endif

 			//表格选项
			case Set_TableNum:
				if( uStaFlag.bits.TableNum )
					Disp_Table2();
				else
					Disp_Table1();
				break;
			#endif

  			//关机保存参数，并还原当前任务变量
			default:
				I2C_masterInit();
				L_Buf = (uStaFlag.g_StatusFlag >> 2) & 0x01;
				I2C_Byte_W(I2C_Add_Table, L_Buf);				//保存黑体修正表格
				Delay1ms(5);

				//语种
				#if Have_Voice_Func
					if( g_LLCode == lang_En)
						I2C_Byte_W(I2C_Add_Voice, lang_En);		//保存当前语音语言
					else
						I2C_Byte_W(I2C_Add_Voice, lang_Ch);		//保存当前语音语言
					Delay1ms(5);
					AM5BA_Power_Disable();
				#endif

				I2C_Disable();

				//还原变量，保证下次进入首先初始化起始设置项
				F_FirstEnter_SetMode = 0;

				//进入关机
				eMain_Task = Task_Sleepmode;
				break;
		}
	}

	//非加速按时启动消隐
	if( !uKeyContinue.bits.TKeyContinue )
		Time_Blink();
}

/**************************************************************************
函数名称：	void Time_Blink(void)
函数功能：	消隐、显示当前设置项
输入参数：	g_Blink
输出参数：	lcd
返回值  ：	无
占用空间：	TBD
备    注：	20ms作为时基
**************************************************************************/
void Time_Blink(void)
{
	g_Blink_count ++;

	//消隐
	if( g_Blink_count == 1 )
	{
		//年月日时分使能消隐
		switch( eSetTask )
		{
			case Set_Hour:
			case Set_Minute:
			case Set_Year:
			case Set_Month:
			case Set_Day:
				Clr_SetTime(g_Blink);	//消隐当前设置项
				break;
			default:
				break;
		}
	}
	//显示
	if( g_Blink_count == 51 )
	{
		switch( eSetTask )
		{
  			//时
			case Set_Hour:
  			//分
			case Set_Minute:
				Disp_Time(1,uSetFlag.bits.TimeFormat,g_Hour,g_Minute);
				break;

  			//年
			case Set_Year:
				Disp_Year(g_Year);
				break;

  			//月
			case Set_Month:
   			//日
			case Set_Day:
				Disp_Time(0,uSetFlag.bits.TimeFormat,g_Month,g_Day);
				break;

			default:
				break;
		}
	}
	if(	g_Blink_count == 102 )
		g_Blink_count = 0;
}
