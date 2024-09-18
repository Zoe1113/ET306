/**************************************************************************
文件名称：	App_Sleep.c
说    明：	关机模式（应用层）
作    者:	Liaoy
版    本：	V1.0
芯	  片:	SN8P29XX
修订记录：
**************************************************************************/
#include "Include.h"

eSleep_Status eSleepTask_Sta;

void App_Sleep(void)
{
	static uint8 l_buf;

	switch ( eSleepTask_Sta )
	{
		//关机初始化
		case Sleep_false:

			//请养成习惯，还原主任务相关变量
			//如果进入过检验模式或黑体模式，则需初始化

			if( eTestmode_num == Insptectmode )
			{
				eTestmode_num = Foreheadmode;
                TimeAndMode_Set();
				CF_Check();
                Clr_All_Memory();
			}
            else if( eTestmode_num == Blackbodymode )
            {
                eTestmode_num = Foreheadmode;
            }

			// 关闭测距
			LTR553_DisInit(); 
			//主要变量初始化（错误清0）
			// uStaFlag.g_StatusFlag = 0;
			uErrFlag.g_ErrFlag = 0;

			//各任务状态初始化
			eReadyTask_Sta = Ready_Init;
			eInitTask_Sta = Init_Set;
			eBle_Sta = Ble_Disable;	

            Er2_Display_Sound(RESET);//复位Er2错误

			#if Have_Voice_Func
				/*清空语音处理函数的内容*/
				PlayStatueParam(2 , 0 , 0);
				// PlayStatueParam(1 , Play_Stop,0);
				AM5BA_Send_Cmd(LL_Stop, SS_Stop, Nodata);
			#endif

			F_Mem_FirstEnter = 0;
			F_FirstEnter_SetMode = 0;

			// 关蜂鸣
			FTC2ENB = 0 ;		//关闭TC0定时器
			FPWM7OUT = 0 ;		//关闭 PT10 pwm 4KHZ输出
			Port_BZ = 0;
			
			LED_CloseAll();	//关背光
			Disp_OFF();
			Delay10ms(50);
			Clr_Disp();
			eSleepTask_Sta = Sleep_waitkey;
			break;

		//等待按键释放
		case Sleep_waitkey:
			//如果关机时一直长按则进入黑体模式(此处与原汇编不一样)
			if ( uKeyPress.bits.OKeyPress )
			{
				if( uKeyHold.bits.OKeyHold && !uStaFlag.bits.LowBat)
				{
					lcd_point_en();	//显示小数点

					#if Have_Voice_Func
						if( uSetFlag.bits.VoiceEnable )
						{
                            AM5BA_SPI_Init();
							AM5BA_Power_Enable();
							PlayStatueParam(2 , 0 , 0);
							AM5BA_Send_Cmd(LL_Broadcast, SS_Di, Nodata);
							Delay10ms(1);
						}
					#else
						BZ_Beep400();
						BZ_Beep400();
						BZ_Beep400();
					#endif

					while( !Port_On )	//等待释放进入
                    {
                        WDTR = 0x5A;        // Clear WDTR Dog
                    }
					Disp_CAL();	//显示CAL表示进入黑体模式
					Delay10ms(100);
                    Er2_Display_Sound(RESET);  //复位Er2错误，可能存在黑体时首次Er2无声
					Disp_Code(Soft_Code);	//显示程序编码
					Disp_Version(Soft_External_Version);	//显示对外程序版本
					Delay10ms(100);
					HalKey_KeyClr();
					Adc_Channel_Init(TPTONTC);	//某些模式会只采集tp故必须切回ntc采集
					eTestmode_num = Blackbodymode;	//代表进入黑体模式
					eSleepTask_Sta = Sleep_false;	//设置当前任务状态为初始状态
					eMain_Task = Task_ReadyMode;
					eReadyTask_Sta = Ready_Init;	//进入ready模式
				}
			}
			else
			{
				eSleepTask_Sta = Sleep_true;
			}
			break;

		//完全关机状态
		case Sleep_true:
            #if Distence_En
                LTR553_DisInit();
            #endif
			Drv_UartTX_Disable();	//关UART功能
			I2C_Disable();		//关I2C
			GPIO_PowerDown();	//IO口省电设置

			FCLKMD = 1;			//切到Slow mode
			NOP(2);
			FSTPHX = 1;			//关IHRC
			NOP(2);
			FDA1EN = 0;			//关DAC1
			FDA2EN = 0;			//关DAC2
			FOPA1EN = 0;		//关OP1
			FOPA2EN = 0;		//关OP2
			FAMPEN = 0 ;		//关PGA
			FPCHPEN = 0 ;		//关PGA chopper
			FACHPEN = 0 ;		//关ADC chopper
			FADC1EN = 0 ;		//关ADC1
			FADC2EN = 0;		//关ADC2
			FAVEN = 0 ;			//关AVE电压
			FACMEN = 0 ;		//关ACM电压
			FAVDDREN = 0 ;		//关avddr电压
			FBGCHP = 0;			//关bandgap chooper
			FBGREN = 0 ;		//关bandgap电压
			FLCDBNK = 1 ;		//All of the LCD dots off
			FLCDEN = 0 ;		//关LCD
			FLCDMOD0 = 1 ;
			FLCDMOD1 = 1 ;		//LCD Mode All OFF
			FLBTEN = 0 ;		//关低电压检测
			FTC0ENB = 0;		//关TC0 timer
			FTC1ENB = 0;		//关TC1 timer
			FTC2ENB = 0;		//关TC2 timer
			INTEN0 = 0;			//所有中断除能
			INTEN1 = 0;			//所有中断除能
			FGIE = 0 ;	        //关总中断
			FCPUM1 = 1;		//Green mode（不能关T0模块）
			NOP(2);

			//无按键按下
			l_buf = 1;
			while(l_buf)
			{
				 while( Port_On && Port_Test )
				 {
					WDTR = 0X5A;	//喂狗
					if( FT0IRQ )
					{
						FT0IRQ = 0;
						Update_SysTime();	//系统时间更新
						FCPUM1 = 1;		//Green mode（不能关T0模块）
						NOP(2);
					}
				 }
				 Delay50us(4);	//green mode fcpu=32768/4=8k，是normal模式的250分之一，故实际延迟去抖为50ms
				 if( !Port_On || !Port_Test )
				 {
					l_buf = 0;
				 }
			}

			FSTPHX = 0;		//开IHRC
			NOP(2);
			FCLKMD = 0;		//关Slow模式
			NOP(2);

			GPIO_Init();	//IO口设置
			Lcd_Init();		//Lcd设置
			TC1Init();		//TC1设置（10ms）
			FGIE = 1;

			HalKey_KeyClr();	//清所有按键信息
			HalKey_Set_KeyMode(Func_Long, &sOnKey);		//开机键设为长按
			HalKey_Set_KeyMode(Func_Long, &sTestKey);	//测量键设为长按
			l_buf = 0;
			eSleepTask_Sta = Sleep_wakeup;
			break;

		//按键唤醒等待
		case Sleep_wakeup:
			l_buf ++;
			//去抖80ms，保证扫键程序执行
			if( l_buf > 8 )
			{
				//测量键长按3s切换单位
				if( uKeyPress.bits.TKeyPress && uSetFlag.bits.Unit_Change == Unit_Change_En )
				{
					if( uKeyHold.bits.TKeyHold )
					{
                         //低电压检测
                        #if Second_LVD == 1
                           LBT_Chk();
                        #else
                           LVD_Init();
                           LVD_Chk();
                        #endif						//二级电压检测
                        if( uStaFlag.bits.LowBat )
                        {
                           eSleepTask_Sta = Sleep_true;
                        }
                        else
                        {
                            #if Have_Voice_Func
							AM5BA_SPI_Init();
							AM5BA_Power_Enable();
							PlayStatueParam(2 , 0 , 0);
                         	PlayStatueParam(1 , Play_VolumeMax,0);
                            AM5BA_Send_Cmd(LL_Broadcast, SS_Di, Nodata);
							Delay10ms(1);
                            #else
                                BZ_Beep125();
                            #endif
                            eSleepTask_Sta = Sleep_false;	//还原当前任务状态
                            eMain_Task = Task_Unitmode;
                            //进入设置态和快进为同一按键适用（当然非同一个按键也适用这样的写法）
                            HalKey_KeyClr();	//清除所有按键信息
                            App_SetMode();
                            while(!Port_Test)
                            {
                                WDTR = 0x5A;        // Clear WDTR Dog
                            }
                        }
					}
				}
				else
				{
					eSleepTask_Sta = Sleep_true;	//默认关机
					if( uKeyPress.bits.OKeyPress )
					{
						eSleepTask_Sta = Sleep_End;	//只有开机键运行开机
					}
				}
			}
			break;

		//结束睡眠
		case Sleep_End:
			eSleepTask_Sta = Sleep_false;
			eMain_Task = Task_InitMode;
			eTestmode_num = Foreheadmode;     //开机默认为额温模式
			HalKey_Set_KeyMode(Func_Long, &sOnKey);		//开机键设为长按
			HalKey_Set_KeyMode(Func_Short_Long, &sTestKey);	//测量键设为短长按
			HalKey_Set_KeyMode(Func_Short_Long, &sModeKey);	//模式键为短长按
			#if Have_Voice_Func
				AM5BA_SPI_Init();
				AM5BA_Power_Enable();
				PlayStatueParam(2 , 0 , 0);
				PlayStatueParam(1 , Play_VolumeMax,0);
			#endif
		default:
			break;
	}
}
