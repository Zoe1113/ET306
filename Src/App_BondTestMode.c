/**************************************************************************
文件名称：	App_BondTestMode.c
说    明：	绑定测试模式（应用层）
作    者:	Liaoy
版    本：	V1.0
芯	  片:	SN8P29XX
备    注:
修订记录：
**************************************************************************/
#include "Include.h"

//绑定测试模式任务
enum eBondTestModeTask
{
	BondTest_Init = 0,
	BondTest_Disp1 ,
	BondTest_Disp2 ,
	BondTest_Ntc ,
	BondTest_Tp ,
	BondTest_Version ,
	BondTest_Sensor ,
	BondTest_Distance,
	BondTest_Store,
	BondTest_Err,
	BondTest_End
}eBondTestTask;

//此流程属于顺序执行的死循环程序，所有主程序所有时间轮询函数失效，请留意！
//调试态ON键关机，Test键切换步骤
void App_BondTestMode(void)
{
	uint8 Dis_mode=1;
	switch( eBondTestTask )
	{
		case BondTest_Init:
			#if Func_debug
				Drv_UartTX_Init();
			#endif
			Drv_Adc_Init();
			Drv_Adc_Channel_Set(ACM_ACM);
			#if Have_Voice_Func
				AM5BA_SPI_Init();
				AM5BA_Power_Enable();
				PlayStatueParam(2 , 0 , 0);
				PlayStatueParam(1 , Play_Stop,0);
				PlayStatueParam(1 , Play_VolumeMax,0);
				PlayStatueParam(1 , Play_Di,0);
				App_PlayVoice3();
				Delay10ms(1);
				App_PlayVoice3();
				Delay10ms(1);
				App_PlayVoice3();
				// AM5BA_SPI_Init();
				// AM5BA_Power_Enable();
				// eAMK_PlayStatus = Play_Stop;
				// App_PlayVoice3();
				// Delay10ms(1);
				// eAMK_PlayStatus = Play_VolumeMax;
				// App_PlayVoice3();
				// Delay10ms(1);
				// eAMK_PlayStatus = Play_Di;
				// App_PlayVoice3();
			#else
				BZ_Beep125();
			#endif
			eBondTestTask = BondTest_Disp1;
			break;

		//显示测试画面1
		case BondTest_Disp1:
			Disp_Debug1();
			LED_Green_En();
			Delay10ms(30);
			while( !Get_Adc_Avg() );
			g_AdcDoff = g_AdcSum;
			while( Port_Test );
			eBondTestTask = BondTest_Disp2;
			break;

		//显示测试画面2，并进行Ntc采集
		case BondTest_Disp2:
			Disp_Debug2();
			LED_Green_Dis();
			#if Func_3color
				LED_Yellow_En();
			#endif
			F_Enter_Get_Ntc = 0;
			while( !Get_Ntc_Count() );
			while( Port_Test );
			Ntc_Caculate();
			eBondTestTask = BondTest_Ntc;
			break;

		//进行Ntc判定显示相应画面
		case BondTest_Ntc:
			Clr_Disp();
			if( Port_Debug == 0 )
			{
				//绑定厂检测
				if ( g_NtcCount < 0x2793  &&  g_NtcCount > 0x268D )
					Disp_DebugPASn(2);
				else
					Disp_ErN(2);

				//将无法测试的IO口全部放这里测试（IO口配置要正确），显示内容与绑定文件统一
				if( !Port_CF && !Port_Change_CF && !Port_Mode )
				{
					lcd_forehead_en();
					lcd_obj_en();
					lcd_smileface_en();
					lcd_voice_en();
				}
			}
			else
			{
				//产线检测
				NtcTable_Check();
				if( uErrFlag.bits.Er2 )
					Disp_ErN(2);
				else
					Disp_DebugPASn(2);		//可以考虑直接显示温度
			}
			#if Func_3color
				LED_Yellow_Dis();
				LED_Red_En();
			#endif
			Drv_PGA_Init(Adc_PGA_Gain);
			Drv_Adc_Channel_Set(AI3_AI4);		//切换到Tp采集
			while( !Get_Adc_Avg());
			g_TpCount = g_AdcSum;
			Delay10ms(50);
			while( Port_Test );
			eBondTestTask = BondTest_Tp;
			break;

		//进行Tp测试显示相应画面
		case BondTest_Tp:
			Clr_Disp();
			LED_CloseAll();
			//需要一个热源进行判定，但不可以超过150度以排除断线的Adc count
			if( g_TpCount > 0x014C && g_TpCount < 4000 )
			{
				Disp_DebugPASn(1);
			}
			else
			{
				Disp_ErN(1);
				Clr_ModeSign();
			}
			Delay10ms(50);
			while( Port_Test );
			eBondTestTask = BondTest_Version;
			break;

		//显示程序编码和版本
		case BondTest_Version:
			Clr_Disp();
			Disp_Code(Soft_Code);
			Disp_Version(Soft_Internal_Version);
			Delay10ms(50);
			while( Port_Test );
			eBondTestTask = BondTest_Sensor;
			break;

		//显示传感器名称
		case BondTest_Sensor:
			Disp_Sensor_Name();
			Delay10ms(50);
			while( Port_Test )
			{
				if( !Port_Cal )
				{
					//显示传感器参数循环显示
					Disp_Temp(0,1,0,g_AdcDoff);
					Delay10ms(100);
					Disp_Temp(0,1,0,g_OpDoff);
					Delay10ms(100);
					// Disp_Temp(0,1,0,g_OpOffsetDoff);
					// Delay10ms(100);
					Disp_Temp(0,1,0,g_Cali25TP);
					Delay10ms(100);
					Disp_Temp(0,1,0,g_Cali37Data);
					Delay10ms(100);
					Disp_Temp(0,1,0,g_Cali41Data);
					Delay10ms(100);
					Disp_Temp(0,1,0,g_Distance);
					Delay10ms(100);					
					Disp_Sensor_Name();
					Delay10ms(100);		
				}
			}
			#if Distence_En == 1
				eBondTestTask = BondTest_Distance;
			#else
				eBondTestTask = BondTest_Store;
			#endif
			break;

		case BondTest_Distance:
			Disp_JLI();										//显示距离简写
			LTR553_Init();									//初始化测距传感器
			Delay10ms(50);									//延时
			while( Dis_mode )
			{
				uint16 distance_get = LTR553_Disval_back();	//读取当前距离
				Disp_Text_num(distance_get);				//显示距离
				Delay10ms(15);								//延时
				if(  !Port_Test  && !Port_Debug )				//判断是否要退出
					Dis_mode =0;		
			}
			g_Distance = LTR553_Disval_Cail();
			Clr_Disp();
			Tone_Init();
//			Disp_Text_num(g_Distance);
			
			Delay10ms(1);
			//有错直接跳到错误处理状态
			if(( g_Distance<100 ) || ( g_Distance>1000 ) )
			{
				
				Disp_ErN(9);
				eBondTestTask = BondTest_Err;
			}	
			else
			{	//Disp_Temp(1,0,uSetFlag.bits.Unit,g_TpStep_Disp);
				//Disp_Temp(1,1,0,g_Distance);
				Disp_Code(g_Distance);
				while(Port_Test);
				eBondTestTask = BondTest_Store;
			}
			break;

		//存储校准值和校验和
		case BondTest_Store:
			I2C_masterInit();
			g_CheckSum = 0x00;

			g_CheckSum += g_Cali25TP >> 8;
			I2C_Byte_W(I2C_Add_Cali25TP, g_Cali25TP >> 8);
			Delay1ms(5);

			g_CheckSum += g_Cali25TP ;
			I2C_Byte_W(I2C_Add_Cali25TP + 1, g_Cali25TP);
			Delay1ms(5);

			g_CheckSum += g_Cali37Data >> 8;
			I2C_Byte_W(I2C_Add_Cali37TP, g_Cali37Data >> 8);
			Delay1ms(5);

			g_CheckSum += g_Cali37Data;
			I2C_Byte_W(I2C_Add_Cali37TP + 1, g_Cali37Data);
			Delay1ms(5);

			g_CheckSum +=g_Cali41Data >> 8;
			I2C_Byte_W(I2C_Add_Cali41TP, g_Cali41Data >> 8);
			Delay1ms(5);

			g_CheckSum += g_Cali41Data;
			I2C_Byte_W(I2C_Add_Cali41TP + 1, g_Cali41Data);
			Delay1ms(5);

			g_CheckSum +=g_Distance >> 8;
			I2C_Byte_W(Distance_5cm, g_Distance >> 8);
			Delay1ms(5);
			g_CheckSum += g_Distance;
			I2C_Byte_W(Distance_5cm + 1, g_Distance);
			Delay1ms(5);


			I2C_Byte_W(I2C_Add_CheckSum, g_CheckSum);
			Delay1ms(5);

			//检查校验和是否正确，如果错误显示Er
			Param_Check();
			I2C_Disable();

			
			//判定校验和是否错误，错误则显示Er
			if( uErrFlag.bits.Er1 )
			{
				Disp_ErN(1);
				I2C_masterInit();			
				I2C_Byte_W(I2C_Add_IdentifyCode, 0xFF);		//识别码清除保证可以复位擦除
				Delay1ms(1);
				I2C_Disable();
				eBondTestTask = BondTest_Err;
			}
			else
				eBondTestTask = BondTest_End;	//默认正常退出
			break;

		//校准出错等待关机
		case  BondTest_Err:
			Delay10ms(100);
			lcd_colon_clr();
			//Auto_TurnOff_Time_Sel();
			LED_Green_En();
			while(1);
			break;

		//关机，并还原任务状态
		case BondTest_End:
			eBondTestTask = BondTest_Init;		//恢复当前任务以便下回从第一个任务开始
			eMain_Task = Task_Sleepmode;		//进入睡眠模式
			break;

		//关机
		default:
			break;
	}
}