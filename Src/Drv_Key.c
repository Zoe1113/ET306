/**************************************************************************
文件名称：	Drv_Key.c
说    明：	按键处理相关函数集合（驱动层、应用层）
作    者:	Liaoy
版    本：	V1.0
芯	  片:	SN8P29XX
备	  注：	请留意本程序release的用法。
修订记录：
**************************************************************************/
#include "Include.h"

//按键状态eKeySta
enum eKeyStatus
{
	KeySta_Init = 0,	//按键初始化状态
	KeySta_Dither = 1,	//按键去抖状态
	KeySta_Comfirm = 2,	//按键确认状态
	KeySta_Release = 3	//按键释放状态
} eKeySta;

//按键键值eKeyVal
enum eKeyValue
{
	OnKey = 0x01,		 //On Key value
	TestKey = 0x02,		 //Test Key value
	ModeKey = 0x10,		 //Mode Key value	
	SetKey = 0x20,		 //Set Key value  //额温不用
	KeyMask = 0x33		 //按键掩码（p00 p01 p04 p05）
}eKeyVal;

uKey1 uKeyPress;
uKey2 uKeyHold;
uKey3 uKeyRelease;
uKey4 uKeyContinue;

strKey sOnKey, sTestKey, sSetKey, sModeKey;

/**************************************************************************
函数名称：	void App_KeyProcess(void)
函数功能：	按键功能组合处理子程序（应用层）
输入参数：	无
输出参数：	无
返回值  ：	无
占用空间：	TBD
备    注：	仅适用于Task_ReadyMode状态
与扫键程序不同的是，此函数属于应用层，用于识别不同事件产生对应的任务标志位
比如：
1、长按测量键开机3s进入单位切换；→ 在sleep中处理;ok
2、短按开机键开机；→ ok；
3、长按开机键3s进入设置，或长按设置键3s进入设置；→ 全显的在init模式处理，不全显的在sleep处理；ok
4、Ready模式长按开机键3s进入记忆；→ ok，在本程序中处理；ok
5、Ready模式长按开机键3s到关机再长按3s进入校准；→ ok，在sleep中处理；
6、Ready模式长按开机键并立即长按测量键1.2s进行耳物温切换；→ ok
7、Ready模式检测io进入绑定、系数调整等；ok
8、Ready模式检测耳套；ok
9、长按开机、两次按下测量进入生产态；ok；
**************************************************************************/
/**************************************************************************
函数名称：	void App_ReadyModeTKeyProcess(void)
函数功能：	ReadyMode下的开机和测量
输入参数：	uKeyPress.bits.TKeyPress、!uKeyRelease.bits.TKeyRelease、
输出参数：	无
返回值  ：	无
占用空间：	TBD
**************************************************************************/
void App_ReadyModeTKeyProcess(void)
{
#if Have_Ntc_Fun
	if( eTestmode_num == Airmode )
	{
		uKeyRelease.bits.TKeyRelease = uKeyPress.bits.TKeyPress;
		return;
	}
#endif
	//测量键处理部分
	if( uKeyPress.bits.TKeyPress && !uKeyRelease.bits.TKeyRelease && eReadyTask_Sta == Ready_ReadyOk)
	{
		Auto_TurnOff_Time_Sel();	//按下关机时间清0

		LTR553_Init();
		//关背光
		LED_CloseAll();
		lcd_badface_clr();
		lcd_smileface_clr();
		
		eMain_Task = Task_ReadyMode;
		//准备进入测量模式
		eReadyTask_Sta = Ready_DistanceCheck;
	}

	if( !uKeyPress.bits.TKeyPress )
	{
		uKeyRelease.bits.TKeyRelease = 0;
	}
}

/**************************************************************************
函数名称：	void App_ReadyModeOKeyProcess(void)
函数功能：	ReadyMode下的关机和进记忆
输入参数：	uKeyPress.bits.OKeyPress、!uKeyRelease.bits.OKeyRelease、uKeyHold.bits.OKeyHold
输出参数：	无
返回值  ：	无
占用空间：	TBD
**************************************************************************/
void App_ReadyModeOKeyProcess(void)
{
	if( uKeyPress.bits.OKeyPress )
	{
		uKeyRelease.bits.OKeyRelease = 0;
		//长按3s进记忆或关机（Er2错误，禁止进入记忆）
		if(	uKeyHold.bits.OKeyHold && !uErrFlag.bits.Er2 )
		{
            Auto_TurnOff_Time_Sel();	//按下关机时间清0
			// 非记忆模式长按3s进入记忆模式
			eMain_Task = Task_Memorymode;
			sOnKey.g_Key_Hold_cnt = 0;	//按键计时清0保证再次长按3s
			uKeyHold.bits.OKeyHold = 0;
			uKeyPress.bits.TKeyPress = 0;	//防止触发测量（215切换物温是On+Set键，非test键）
			//切换模式状态标志处理
			uErrFlag.g_ErrFlag = 0;		//清错误标志位
		}
	}
	else
	{
		//判断开机键按下后是否抬起（3s内非长按抬起关机）
		if( uKeyRelease.bits.OKeyRelease && !uKeyHold.bits.OKeyHold)
		{
			//如果处于准备好阶段且不在记忆模式，按下M键后抬起则关机
			if( eMain_Task != Task_Memorymode )
			{
				uKeyRelease.bits.OKeyRelease = 0;
				eReadyTask_Sta = Ready_Init;
				eMain_Task = Task_Sleepmode;
			}
		}
	}
}

/**************************************************************************
函数名称：	void App_ReadyModeOKeyProcess(void)
函数功能：	ReadyMode下的模式切换和声音开关
输入参数：	uKeyPress.bits.OKeyPress、!uKeyRelease.bits.OKeyRelease、uKeyHold.bits.OKeyHold
输出参数：	无
返回值  ：	无
占用空间：	TBD
**************************************************************************/
void App_ReadyModeMKeyProcess(void)
{
    if(!uErrFlag.bits.Er2)
    {
        #if !nation
            //没按键则清抬起标志
            if( uKeyRelease.bits.MKeyRelease)				//如果模式按键没按下
            {
                Auto_TurnOff_Time_Sel();	//按下关机时间清0
                uSetFlag.bits.VoiceEnable = !uSetFlag.bits.VoiceEnable;
                Disp_VoiceSign();				
                if(uSetFlag.bits.VoiceEnable ==1)  
                {
                    #if Have_Voice_Func
                        PlayStatueParam(2 , 0 , 0);
                        PlayStatueParam(1 , Play_Stop,0);
                        PlayStatueParam(1 , Play_Di,0);
                    #else
                        BZ_Beep125();
                    #endif
                }
                else
                {
                    #if Have_Voice_Func
                        AM5BA_Send_Cmd(LL_Stop, SS_Stop, Nodata);
                        Delay10ms(1);
                    #endif
                }
                uKeyRelease.bits.MKeyRelease = 0;		//清除抬起标志
            }
        #endif

        #if Func_Obj
			//长按设置键切换测量模式
			#if Have_Ntc_Fun
			if( eMain_Task == Task_ReadyMode && (eReadyTask_Sta == Ready_ReadyOk || eReadyTask_Sta == Ready_DisAir) &&
				(eTestmode_num == Objectmode || eTestmode_num == Foreheadmode || eTestmode_num == Airmode) )
			#else
            if( (eTestmode_num == Objectmode || eTestmode_num == Foreheadmode) )
			#endif
            {
                if( uKeyHold.bits.MKeyHold && !uKeyRelease.bits.MKeyRelease )
                {
                    Auto_TurnOff_Time_Sel();	//按下关机时间清0

                    uKeyHold.bits.MKeyHold = 0;
                    uKeyRelease.bits.MKeyRelease = 1;
                    lcd_badface_clr();	//清哭脸
                    lcd_smileface_clr();	//显笑脸
					#if Have_Ntc_Fun
					if( eTestmode_num == Foreheadmode )
						eTestmode_num = Objectmode;
					else if( eTestmode_num == Objectmode )
						eTestmode_num = Airmode;
					else
						eTestmode_num = Foreheadmode;
					#else
                    if( eTestmode_num == Objectmode )
                    {
                        eTestmode_num = Foreheadmode;
                        lcd_forehead_en();	//清除额温标志
                        lcd_obj_clr();		//清除物温标志					
                    }
                    else
                    {
                        eTestmode_num = Objectmode;
                        lcd_forehead_clr();	//清除额温标志
                        lcd_obj_en();		//清除物温标志					
                    }
					#endif
					Disp_Ready();	//首次开机必须显示_ _._
                    //切换模式，各标志位初始化
                    Adc_Channel_Init(TPTONTC);		//重新采集ntc
                    F_Mem_FirstEnter = 0;	//清首次进入记忆模式标志位
                    uErrFlag.g_ErrFlag = 0;	//清除所有错误
                    eReadyTask_Sta = Ready_Refresh;

                    /*模式新增，按键切换状态的时候增加声音功能*/
                    #if Have_Voice_Func
                        PlayStatueParam(2 , 0 , 0);
                        PlayStatueParam(1 , Play_Stop,0);
                        PlayStatueParam(1 , Play_Di,0);
                    #else
                        BZ_Beep50();
                        BZ_Beep50();		//蜂鸣2声
                    #endif

                }
            }
        #endif
    }

	//没按键则清抬起标志
	if( !uKeyPress.bits.MKeyPress )
	{
		uKeyRelease.bits.MKeyRelease = 0;
	}
}


void App_MemoryModeOKeyProcess(void)
{
	//开机键处于按下状态时各种情形
	if( uKeyPress.bits.OKeyPress )
	{
		uKeyRelease.bits.OKeyRelease = 0;
		//长按3s进记忆或关机（Er2错误，禁止进入记忆）
		if(	uKeyHold.bits.OKeyHold)
		{
			//记忆模式长按3s进入关机模式，并清除必要设定
			sOnKey.g_Key_Hold_cnt = 0;	//按键计时清0保证再次长按3s
			uKeyHold.bits.OKeyHold = 0;
			eReadyTask_Sta = Ready_Init;
			eMain_Task = Task_Sleepmode;
		}
	}
}

void App_MemoryModeTKeyProcess(void)
{
	//测量键处理部分
	if( uKeyPress.bits.TKeyPress && !uKeyRelease.bits.TKeyRelease && !uErrFlag.bits.Er2)
	{
		Auto_TurnOff_Time_Sel();	//按下关机时间清0
		//关背光
		LED_CloseAll();
		lcd_mem_clr();	//消隐记忆符号
		lcd_badface_clr();
		lcd_smileface_clr();
        if(eTestmode_num != Insptectmode)
        {
            Disp_Time(1,uSetFlag.bits.TimeFormat,g_HourMem,g_MinuteMem);
        }
		
		eMain_Task = Task_ReadyMode;
#if Have_Ntc_Fun
		if( eTestmode_num == Airmode )
		{
			eReadyTask_Sta = Ready_Refresh;
			return;
		}
#endif
		LTR553_Init();
		//准备进入测量模式
		eReadyTask_Sta = Ready_DistanceCheck;

	}

	if( !uKeyPress.bits.TKeyPress )
	{
		uKeyRelease.bits.TKeyRelease = 0;
	}
}

void App_MemoryModeMKeyProcess(void)
{
	#if !nation
		//没按键则清抬起标志
		if( uKeyRelease.bits.MKeyRelease && !uErrFlag.bits.Er2)				//如果模式按键没按下
		{
			Auto_TurnOff_Time_Sel();	//按下关机时间清0
			uSetFlag.bits.VoiceEnable = !uSetFlag.bits.VoiceEnable;
			Disp_VoiceSign();				
			if(uSetFlag.bits.VoiceEnable ==1)  
			{
				#if Have_Voice_Func
					PlayStatueParam(2 , 0 , 0);
					PlayStatueParam(1 , Play_Stop,0);
					PlayStatueParam(1 , Play_Di,0);
				#else
					BZ_Beep125();
				#endif
			}
			else
			{
				#if Have_Voice_Func
					AM5BA_Send_Cmd(LL_Stop, SS_Stop, Nodata);
					Delay10ms(1);
				#endif
			}
			uKeyRelease.bits.MKeyRelease = 0;		//清除抬起标志
		}
	#endif
	//没按键则清抬起标志
	if( !uKeyPress.bits.MKeyPress )
	{
		uKeyRelease.bits.MKeyRelease = 0;
	}
}

/**************************************************************************
函数名称：	uint8 HalKey_ReadKeyVal(void)
函数功能：	读取按键键值
输入参数：	P0
输出参数：	无
返回值  ：	L_keydata（按键键值）
占用空间：	TBD
备    注：	无
**************************************************************************/
uint8 HalKey_ReadKeyVal(void)
{
	uint8 L_keydata;
	L_keydata = P0 & KeyMask;
	L_keydata ^= KeyMask;	//低电平按下需异或处理
	return L_keydata;
}

/**************************************************************************
函数名称：	void HalKey_KeyScan(void)
函数功能：	扫键函数
输入参数：	无
输出参数：	uOTKeyFlag、uSMKeyFlag
返回值  ：	无
占用空间：	TBD
备    注：	无
**************************************************************************/
void HalKey_KeyScan(void)
{
	uint8 L_Keydata;
	L_Keydata = HalKey_ReadKeyVal();
	HalKey_Scan(L_Keydata & OnKey, &sOnKey);
	HalKey_Scan(L_Keydata & TestKey, &sTestKey);
	HalKey_Scan(L_Keydata & SetKey,  &sSetKey);
	HalKey_Scan(L_Keydata & ModeKey, &sModeKey);
}

/**************************************************************************
函数名称：	void HalKey_KeyScan(void)
函数功能：	扫键函数
输入参数：	无
输出参数：	uOTKeyFlag、uSMKeyFlag、uKeyRelease、g_KeyContinue_Flag、g_KeyPress_Flag、g_KeyHold_Flag
返回值  ：	无
占用空间：	TBD
备    注：	uKeyRelease必须手动清除
**************************************************************************/
void HalKey_Scan(uint8 L_Keydata, strKey *sKey)
{
	switch (sKey->g_Key_Status)
	{
		//按键等待状态
		case KeySta_Init:
			if (L_Keydata) //如有按键按下
			{
				sKey->g_Key_Hold_cnt = 0;
				sKey->g_Key_Val = L_Keydata;
				// uKeyRelease.g_KeyRelease_Flag &= ~L_Keydata;		//抬起必须手动清除
				sKey->g_Key_Status = KeySta_Dither;
			}
			break;
		//按键去抖状态
		case KeySta_Dither:
			if ( sKey->g_Key_Val == L_Keydata )
			{
				sKey->g_Key_Hold_cnt ++;
				if ( sKey->g_Key_Hold_cnt > CNT_Dither)
				{
					sKey->g_Key_Status = KeySta_Comfirm;
					uKeyPress.g_KeyPress_Flag |= L_Keydata;	//置已按下标志位
				}
			}
			else
			{
				sKey->g_Key_Status = KeySta_Init;
			}
			break;
		//按键确认状态
		case KeySta_Comfirm:
			if (L_Keydata == sKey->g_Key_Val)
			{
				if (sKey->g_Key_Hold_cnt < 0xFE) //不可超出否则从0开始
				{
					sKey->g_Key_Hold_cnt ++;
				}
				if (sKey->g_Key_Hold_cnt > sKey->g_Key_preset_cnt)
				{
					uKeyHold.g_KeyHold_Flag |= L_Keydata;	//置按键长按标志位
					//如果使能加速按
					if ( sKey->g_KeyFun & En_Cp )
					{
						uKeyContinue.g_KeyContinue_Flag |= L_Keydata;	//置按键加速按标志位
						sKey->g_Key_Hold_cnt = sKey->g_Key_preset_cnt - CNT_CPInterval;
					}
				}
			}
			else
			{
				sKey->g_Key_Status = KeySta_Release;
			}
			break;
		//按键释放状态
		case KeySta_Release:
			if (!L_Keydata)
			{
				uKeyHold.g_KeyHold_Flag &= ~sKey->g_Key_Val;
				uKeyPress.g_KeyPress_Flag &= ~sKey->g_Key_Val;
				uKeyContinue.g_KeyContinue_Flag &= ~sKey->g_Key_Val;
				uKeyRelease.g_KeyRelease_Flag |= sKey->g_Key_Val;
				sKey->g_Key_Status = KeySta_Init;
			}
			break;
		default:
			break;
	}
}

/**************************************************************************
函数名称：	void HalKey_Set_KeyMode(uint8 function, struct strKey *sKey )
函数功能：	开机键按键功能设置
输入参数：	mode（短按/长按/超长按/加速按/无设定默认为长按）
输出参数：	sKey->g_KeyFun（按键功能）、sKey->g_Key_preset_cnt（按键计数器初值）
返回值  ：	无
占用空间：	TBD
备    注：	无
**************************************************************************/
void HalKey_Set_KeyMode(uint8 function, strKey *sKey )
{
	switch (function)
	{
		case Func_Short:
			sKey->g_KeyFun &= ~En_Cp; 	//非加速按
			sKey->g_Key_preset_cnt = CNT_Invalid;
			break;
		case Func_Short_Long:
			sKey->g_KeyFun &= ~En_Cp;	//非加速按
			sKey->g_Key_preset_cnt = CNT_ShortLong;
			break;
		case Func_Long:
			sKey->g_KeyFun &= ~En_Cp;	//非加速按
			sKey->g_Key_preset_cnt = CNT_LongPress;
			break;
		case Func_Short_Continue:
			sKey->g_KeyFun |= En_Cp; 	//加速按
			sKey->g_Key_preset_cnt = CNT_EnterCP;
			break;
		default:
			sKey->g_KeyFun &= ~En_Cp; 	//非加速按
			sKey->g_Key_preset_cnt = CNT_LongPress;
			break;
		}
}

/**************************************************************************
函数名称：	void HalKey_KeyClr(void)
函数功能：	清除所有按键信息（非所有，重点部分）
输入参数：	g_KeyHold_Flag、g_KeyPress_Flag、g_KeyRelease_Flag、g_KeyContinue_Flag、g_Key_Val（键值）、g_Key_Status（按键状态）
输出参数：	g_KeyHold_Flag、g_KeyPress_Flag、g_KeyRelease_Flag、g_KeyContinue_Flag、g_Key_Val（键值）、g_Key_Status（按键状态）
返回值  ：	无
占用空间：	TBD
备    注：	无
**************************************************************************/
void HalKey_KeyClr(void)
{
	uKeyHold.g_KeyHold_Flag = 0;
	uKeyPress.g_KeyPress_Flag = 0;
	uKeyRelease.g_KeyRelease_Flag = 0;
	uKeyContinue.g_KeyContinue_Flag = 0;
	sOnKey.g_Key_Val = 0;
	sTestKey.g_Key_Val = 0;
	sSetKey.g_Key_Val = 0;
	sModeKey.g_Key_Val = 0;
	sOnKey.g_Key_Status = 0;
	sTestKey.g_Key_Status = 0;
	sSetKey.g_Key_Status = 0;
	sModeKey.g_Key_Status = 0;
}
