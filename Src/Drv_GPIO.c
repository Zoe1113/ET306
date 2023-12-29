/**************************************************************************
文件名称：	Drv_GPIO.c
说    明：	GPIO初始化函数集合（驱动层）
作    者:	Liaoy
版    本：	V1.0
芯	  片:	SN8P29XX
修订记录：
**************************************************************************/
#include "Include.h"

/**************************************************************************
函数名称：	Cal_Inspect_Detect()
函数功能：	校准模式、绑定模式入口检测
输入参数：	Port_Debug、Port_Cal
输出参数：	uSetFlag
返回值  ：	无
占用空间：	TBD
备    注：	无
**************************************************************************/
void Cal_Inspect_Detect(void)
{
	//绑定检测模式、校温检测模式、系数调整模式判断
	if( !Port_Debug && Port_Cal )
	{
		if ( eTestmode_num == Insptectmode )
		{
			#if ParamModif
			LED_CloseAll();
			eMain_Task = Task_ParamModifymode;	//生产模式短路debug口则进入系数调整模式
			#endif
		}
		else
		{
			eSetTask = Set_TimeFormate;		//设置态恢复状态
			F_FirstEnter_SetMode = 0;
			eMain_Task = Task_BondTestmode;	//用户模式下短路debug进入绑定检测模式
		}
	}

	//设置态决不允许进入校温，汇编和C的程序结构不一样，未初始化adc
	if( !Port_Cal && !Port_Debug && eMain_Task == Task_ReadyMode )
	{
        #if Func_Ble
            F_Ble_En = Disable;		//开启蓝牙
            Port_Ble_En = Disable;	//蓝牙睡眠重启
        #endif
		eMain_Task = Task_Calimode;		//用户模式下短路debug和cal进入校温模式
	}
}

/**************************************************************************
函数名称：	CF_Check()
函数功能：	单位状态、单位可切换状态查询
输入参数：	Port_CF、Port_Change_CF
输出参数：	uSetFlag
返回值  ：	无
占用空间：	TBD
备    注：	无
**************************************************************************/
void CF_Check(void)
{
	//单位状态检测
	uSetFlag.bits.Unit = Unit_C;
	if( !Port_CF )
	{
		uSetFlag.bits.Unit = Unit_F;
	}

	//单位可切换状态检测
	uSetFlag.bits.Unit_Change = Unit_Change_En;
	if( !Port_Change_CF )
	{
		uSetFlag.bits.Unit_Change = Unit_Change_Dis;
	}
}

/**************************************************************************
函数名称：	GPIO_Init()
函数功能：	IO口初始化设置
输入参数：	P0、P1、P2、P3、P4、P5
输出参数：	P0、P1、P2、P3、P4、P5
返回值  ：	无
占用空间：	TBD
备    注：	无
**************************************************************************/
void GPIO_Init(void)
{
	//SDA/SCL输出为0(因为采用的是硬体I2C),按键输入上拉高电平,XIN/XOUT输入不上拉0,E2供电口输出上拉高
	//0: input mode, 1: output mode
	P0M = 0x2C;			//0b00101100
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P0UR = 0x33;		//0b00110011
	//0: low level, 1: high level
	P0 = 0x3F;			//0b00111111

	//BZ不上拉输出0,MISO输入不上拉高电平,MOSI输出不上拉高电平,SCK输出不上拉高电平,TX输入不上拉高电平（防止向BLE供电）,RX输入不上拉,CE输出上拉高电平,BLE_Busy输入不上拉
	//0: input mode, 1: output mode
	P1M = 0x4D;			//0b01001101
	//0: LCD functon pin, 1: IO pin
	P1SEG = 0xFF;		//均为普通IO口
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P1UR = 0x40;		//0b01000000
	//0: low level, 1: high level
//	P1 = 0xF0;			//0b11110000
	P1 = 0xB0;			//0b10110000

	//P23-P27为seg口，LINK脚输入不上拉高,EN输出上拉低
	//0: input mode, 1: output mode
	P2M = 0x05;			//0b00000001
	//0: LCD functon pin, 1: IO pin
	P2SEG = 0x07;		//0b00000111,P23-P27均为LCD口
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P2UR = 0x05;		//0b00000101
	//0: low level, 1: high level
	P2 = 0x06;			//0b00000110

	//LVD输入不上拉低电平,CF/C/F/CAL/Debug输入上拉高电平,RGB输出不上拉高电平
	//0: input mode, 1: output mode
	P5M = 0xE0;			//0b11100000
	//0: LCD functon pin, 1: IO pin
	P5SEG = 0xFF;		//0b11111111
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P5UR = 0x1F;		//0b00011111
	//0: low level, 1: high level
	P5 = 0xFF;			//0b11111111

	//0: input mode, 1: output mode
	P3M = 0x00;			//均为LCD口
	//0: LCD functon pin, 1: IO pin
	P3SEG = 0x00;		//均为LCD口
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P3UR = 0x00;		//均为LCD口
	//0: low level, 1: high level
	P3 = 0x00;			//均为LCD口

	//0: input mode, 1: output mode
	P4M = 0x00;			//均为LCD口
	//0: LCD functon pin, 1: IO pin
	P4SEG = 0x00;		//均为LCD口
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P4UR = 0x00;		//均为LCD口
	//0: low level, 1: high level
	P4 = 0x00;			//均为LCD口
}


/**************************************************************************
函数名称：	GPIO_PowerDown()
函数功能：	IO口初始化设置
输入参数：	P0、P1、P2、P3、P4、P5
输出参数：	P0、P1、P2、P3、P4、P5
返回值  ：	无
占用空间：	TBD
备    注：	无
**************************************************************************/
void GPIO_PowerDown( void )
{
	//SDA/SCL输出为0(因为采用的是硬体I2C),按键输入上拉高电平,XIN/XOUT输入不上拉0,E2供电口输出不上拉0
	//0: input mode, 1: output mode
	P0M = 0x2C;			//0b00101100
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P0UR = 0x1F;		//0b00010011
	//0: low level, 1: high level
	P0 = 0x1F;			//0b00010011

	//BLE_BUSY输出0,BZ不上拉输出0,MISO/MOSI/SCK/TX均输出不上拉低电平,CE输出上拉高电平
	//0: input mode, 1: output mode
	P1M = 0xFF;			//0b11111111
	//0: LCD functon pin, 1: IO pin
	P1SEG = 0xFF;		//均为普通IO口
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P1UR = 0x40;		//0b01000000
	//0: low level, 1: high level
	P1 = 0x40;			//0b0100 0000

	//P23-P27为seg口，BLE_Link和BLE_EN均输出低电平,其他均为输入上拉高电平
	//0: input mode, 1: output mode
	P2M = 0x05;			//0b00000101
	//0: LCD functon pin, 1: IO pin
	P2SEG = 0x07;		//0b00000111,P23-P27均为LCD口
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P2UR = 0x00;		//0b00000000
	//0: low level, 1: high level
	P2 = 0x00;			//0b00000000

	// #if Second_LVD == 1
		//LVD输入上拉高电平,CF/C/F输出不上拉0，CAL/Debug输入上拉高电平,RGB输入上拉高
		//0: input mode, 1: output mode
		P5M = 0x06;			//0b00000110
		//0: LCD functon pin, 1: IO pin
		P5SEG = 0xFF;		//0b11111111
		//0: disable pullup, 1: enable pullup, pull resistor = 200k
		P5UR = 0xF9;		//0b11111001
		//0: low level, 1: high level
		P5 = 0xF9;			//0b11111001
	// #else
	// 	//LVD输入不上拉低电平,CF/C/F输出不上拉0，CAL/Debug输入上拉高电平,RGB输入上拉高
	// 	//0: input mode, 1: output mode
	// 	P5M = 0x06;			//0b00000110
	// 	//0: LCD functon pin, 1: IO pin
	// 	P5SEG = 0xFF;		//0b11111111
	// 	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	// 	P5UR = 0xF8;		//0b11111000
	// 	//0: low level, 1: high level
	// 	P5 = 0xF8;			//0b11111000
	// #endif

	//0: input mode, 1: output mode
	P3M = 0x00;			//均为LCD口
	//0: LCD functon pin, 1: IO pin
	P3SEG = 0x00;		//均为LCD口
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P3UR = 0x00;		//均为LCD口
	//0: low level, 1: high level
	P3 = 0x00;			//均为LCD口

	//0: input mode, 1: output mode
	P4M = 0x00;			//均为LCD口
	//0: LCD functon pin, 1: IO pin
	P4SEG = 0x00;		//均为LCD口
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P4UR = 0x00;		//均为LCD口
	//0: low level, 1: high level
	P4 = 0x00;			//均为LCD口
}
