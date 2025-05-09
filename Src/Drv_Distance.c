#include "Include.h"

/*****************************************************************
*Module Name: LTR553_Init
*Module Date: 2020-719
*Module Auth: ZCF
*Description: LTR553距离传感器初始化函数
*Module Input：无
*Module Output：无
*Others:
*evision History:
*****************************************************************/
void LTR553_Init(void)
{
    uint16 Compare_Dat;
    I2C_Enable();                           //IIC引脚使能
    I2C_masterInit();
    Delay50us(1000);                        //延时，等待稳定
/*
    //PS使能和增益控制寄存器0x81
    // Gain = 16，    Command = 0x03 
    // For Gain = 32, Command = 0x0B
    // For Gain = 64, Command = 0x0F   
*/
    I2C_DIS_W(0x81,0x03);                
    Delay50us(1000);
/*
    // Set LED Pulse Freq 30kHz (duty cycle 100%, peak curr 100mA)
    Register_Addr = 0x82 // PS_LED register
    Command = 0x1F // Pulse Freq = 30kHz, (duty cyc 100%, peak curr 100mA)
    // For Pulse Freq = 40kHz, (100%, 100mA), Command = 0x3F
    // For Pulse Freq = 50kHz, (100%, 100mA), Command = 0x5F
    // For Pulse Freq = 60kHz, (100%, 100mA), Command = 0x7F
    // For Pulse Freq = 70kHz, (100%, 100mA), Command = 0x9F
    // For Pulse Freq = 80kHz, (100%, 100mA), Command = 0xBF
    // For Pulse Freq = 90kHz, (100%, 100mA), Command = 0xDF
    // For Pulse Freq = 100kHz, (100%, 100mA), Command = 0xFF  

    // Set LED Duty Cycle 25% (pulse freq 60kHz, peak curr 100mA)
    Register_Addr = 0x82 // PS_LED register
    Command = 0x67 // Duty Cycle = 25%, (pulse freq 60kHz, peak curr 100mA)
    // For Duty Cycle = 50%, (60kHz, 100mA), Command = 0x6F
    // For Duty Cycle = 75%, (60kHz, 100mA), Command = 0x77
    // For Duty Cycle = 100%, (60kHz, 100mA), Command = 0x7F

    // Set LED Peak Current 5mA (pulse freq 60kHz, duty cycle 100%)
    Register_Addr = 0x82 // PS_LED register
    Command = 0x78 // Peak Current = 5mA, (pulse freq 60kHz, duty cyc 100%)
    // For Peak Current = 10mA, (60kHz, 100%), Command = 0x79
    // For Peak Current = 20mA, (60kHz, 100%), Command = 0x7A
    // For Peak Current = 50mA, (60kHz, 100%), Command = 0x7B
*/
    I2C_DIS_W(0x82,0x1f);
    Delay50us(1000);

/*
 PS_N_Pulses Register (0x83)
The PS_N_Pulses register controls the number of LED pulses to be emitted   
    num :0x1-0xf   ,1-15鑴夊啿鍙?閫?
*/
    I2C_DIS_W(0x83,0x5);
    Delay50us(1000);
/*
    // Set PS Repeat Rate 50ms
    Register_Addr = 0x84 // PS_MEAS_RATE register
    Command = 0x00 // Meas rate = 50ms

        0000 50ms
        0001 70ms
        0010 100ms (default)
        0011 200ms
        0100 500ms
        0101 1000ms
        0110/0111     2000ms
        1XXX 10ms
    WriteByte(Slave_Addr, Register_Addr, Command) 
*/  
    I2C_DIS_W(0x84,0x00);   
    Delay50us(1000); 
/*
// Set Interrupt Polarity for Active Low, both ALS and PS trigger
Register_Addr = 0x8F // Interrupt Register address
Command = 0x03 // Interrupt is Active Low and both ALS and PS can trigger
// For Active High Interrupt, both trigger, Command = 0x07
// For Active High Interrupt, ONLY ALS trigger, Command = 0x06
// For Active High Interrupt, ONLY PS trigger, Command = 0x05
*/   
    // I2C_DIS_W(0x8F,0x05);   
    // Delay50us(1000);     

/*
    PS Threshold Registers
    // The PS_THRES_UP and PS_THRES_LOW registers determines the upper and
    // lower limit of the interrupt threshold value.
    // Following example illustrates the setting of the PS threshold window of
    // decimal values of 200 (lower threshold) and 1000 (upper threshold)
    Slave_Addr = 0x23 // Slave address of LTR-553 device
    // Upper Threshold Setting (decimal 1000)
    PS_Upp_Threshold_Reg_0 = 0x90 // PS Upper Threshold Low Byte Register address
    PS_Upp_Threshold_Reg_1 = 0x91 // PS Upper Threshold High Byte Register address
    Data1 = 1000 >> 8 // To convert decimal 1000 into two eight bytes register values
    Data0 = 1000 & 0xFF

    WriteByte(Slave_Addr, PS_Upp_Threshold_Reg_0, Data0)
    WriteByte(Slave_Addr, PS_Upp_Threshold_Reg_1, Data1)
    // Lower Threshold Setting (decimal 200)
    PS_Low_Threshold_Reg_0 = 0x92 // PS Lower Threshold Low Byte Register address
    PS_Low_Threshold_Reg_1 = 0x93 // PS Lower Threshold High Byte Register address
    Data1 = 200 >> 8 // To convert decimal 200 into two eight bytes register values
    Data0 = 200 & 0xFF
    WriteByte(Slave_Addr, PS_Low_Threshold_Reg_0, Data0)
    WriteByte(Slave_Addr, PS_Low_Threshold_Reg_1, Data1)
*/  
    // Compare_Dat = 100;
    // I2C_DIS_W( 0x92,100);     //  低位
    // Delay50us(10);   
    // I2C_DIS_W( 0x93,0);    //  高字??
    // Delay50us(10);  

}

/**************************************************************************
函数名称：	LTR553_DisInit()
函数功能：	测距传感器关闭并初始化设置
输入参数：	无
输出参数：	无
返回值  ：	无
占用空间：	TBD
备    注：	无
**************************************************************************/
void LTR553_DisInit(void)
{
    I2C_Enable();                           //IIC引脚使能
    I2C_masterInit();
    Delay50us(1000);                        //延时，等待稳定

    I2C_DIS_W(0x81,0x00);                
    Delay50us(1000);

    I2C_DIS_W(0x82,0x7f);
    Delay50us(1000);

    I2C_DIS_W(0x83,0x1);
    Delay50us(1000);

    I2C_DIS_W(0x84,0x02);   
    Delay50us(1000);   
}


/*****************************************************************
*Module Name: LTR553_Disval_back
*Module Date: 2020-719
*Module Auth: ZCF
*Description: LTR553鐨勮窛绂绘暟鍊艰繑鍥炲嚱鏁?
*Module Input锛? 鏃?
*Module Output锛氭棤
*Others:
*evision History:
*****************************************************************/
uint16 LTR553_Disval_back(void)
{
    uint16 distance;
    I2C_masterInit();
    distance = I2C_DIS_R(0x8d)+(I2C_DIS_R(0x8e)*256);
    return distance;
}

uint16 LTR553_Disval_Cail(void)
{
    uint16 SumData=0;
	uint16 MaxDat=0;             //最大值
	uint16 MinData=0xffff;        //最小值
    uint16 DisData = 0;           //读取的数据暂存
    uint8 i;                      //计数

    for(i=0;i<6;i++)
    {
        DisData = LTR553_Disval_back();
        SumData += DisData;
        if( DisData>MaxDat )
            MaxDat = DisData;
        else if( DisData<MinData )
        {
            MinData = DisData;
        }
        
        Delay10ms(11);           //延时110ms，理论来说这个模块读取间隔保持为100ms即可
    }
    SumData = (SumData - MaxDat-MinData);
    return (uint16)( SumData/4 );
}

