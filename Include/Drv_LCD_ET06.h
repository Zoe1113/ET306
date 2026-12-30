#ifndef _Drv_LCD_ET06_H
#define _Drv_LCD_ET06_H

//底层驱动
sfr	lcd0 = 0xf00 ;
sfr	lcd1 = 0xf01 ;
sfr	lcd2 = 0xf02 ;
sfr	lcd3 = 0xf03 ;
sfr	lcd4 = 0xf04 ;
sfr	lcd5 = 0xf05 ;
sfr	lcd6 = 0xf06 ;
sfr	lcd7 = 0xf07 ;
sfr	lcd8 = 0xf08 ;
sfr	lcd9 = 0xf09 ;
sfr	lcd10 = 0xf0a ;
sfr	lcd11 = 0xf0b ;
sfr	lcd12 = 0xf0c ;
sfr	lcd13 = 0xf0d ;
sfr	lcd14 = 0xf0e ;
sfr	lcd15 = 0xf0f ;
sfr lcd16 = 0xf10 ;

//常用lcd符号宏定义
#define lcd_mem             0x08        //lcd mem sign
#define lcd_bat             0x04        //lcd low battary sign
#define lcd_bat_full        0x08        //满电压符号
#define lcd_colon           0x08        //lcd ?? sign
#define lcd_dash            0x02        //-
#define lcd_am              0x01        //AM
#define lcd_pm              0x02        //PM
#define lcd_timedash        0x08        //time - sign
#define lcd_point           0x08        //???
#if LCD_ET06RT
// HLT84620ZM：奶瓶 P14、房子 P7、额温 P13
#define lcd_badface         0x08
#define lcd_smileface       0x01
#define lcd_forehead        0x08
#define lcd_obj             0x04
#define lcd_voice           0x08
#define lcd_voice_volumn    0x08
#define lcd_tempsign        0x02
#if Have_Ntc_Fun && !Func_Ble
#define lcd_ambient_en()    { lcd9 |= lcd_tempsign; }
#define lcd_ambient_clr()   { lcd9 &= ~lcd_tempsign; }
#endif
#define lcd_badface_en()    { lcd14 |= lcd_badface; }
#define lcd_badface_clr()   { lcd14 &= ~lcd_badface; }
#define lcd_voice_en()      { lcd6 |= lcd_voice; }
#define lcd_voice_clr()     { lcd6 &= ~lcd_voice; }
#define lcd_voice_volumn_en()  { lcd16 |= lcd_voice_volumn; }
#define lcd_voice_volumn_clr() { lcd16 &= ~lcd_voice_volumn; }
#else
#define lcd_badface         0x08        //????
#define lcd_smileface       0x08        //????
#define lcd_forehead        0x02        //??????
#define lcd_obj             0x04        //??????
#define lcd_voice           0x01        //et06
#define lcd_voice_volumn    0x08        //et06
#define lcd_tempsign        0x08

#if Have_Ntc_Fun && !Func_Ble
#define lcd_ambient_en()    { lcd6 |= lcd_tempsign; }
#define lcd_ambient_clr()   { lcd6 &= ~lcd_tempsign; }
#endif
#define lcd_badface_en()    { lcd16 |= lcd_badface; }
#define lcd_badface_clr()   { lcd16 &= ~lcd_badface; }
#define lcd_voice_en()   { lcd9 |= lcd_voice; }
#define lcd_voice_clr()     { lcd9 &= ~lcd_voice; }  //et06
#define lcd_voice_volumn_en()   { lcd14 |= lcd_voice_volumn; }
#define lcd_voice_volumn_clr()   { lcd14 &= ~lcd_voice_volumn; } //et06
#endif
#define lcd_ble             0x08

//显示指定lcd图标
#define lcd_mem_en()    { lcd8 |= lcd_mem; }	    //M点亮
#define lcd_bat_en()    { lcd8 |= lcd_bat; }
#define lcd_bat_full_en()    { lcd0 |= lcd_bat_full; }
#define lcd_colon_en()  { lcd2 |= lcd_colon; }
#define lcd_am_en()     { lcd8 |= lcd_am; }        //AM
#define lcd_pm_en()     { lcd8 |= lcd_pm; }        //PM
#define lcd_timedash_en()   { lcd4 |= lcd_timedash; }    //time - sign
#define lcd_point_en()      { lcd12 |= lcd_point; }
#define lcd_smileface_en()  { lcd9 |= lcd_smileface; }
#define lcd_forehead_en()   { lcd9 |= lcd_forehead; }
#define lcd_obj_en()        { lcd9 |= lcd_obj; }
#define lcd_unit_c_en()     { lcd16 &= 0x08; lcd16 |= 0x05; }
#define lcd_unit_f_en()     { lcd16 &= 0x08; lcd16 |= 0x06; }
//#define lcd_tempsign_en()    { lcd6 |= lcd_tempsign; }
#define lcd_ble_en()    { lcd6 |= lcd_ble; }

//清除指定lcd图标
#define lcd_mem_clr() 	    { lcd8 &= ~lcd_mem; }	//M点亮
#define lcd_bat_clr()       { lcd8 &= ~lcd_bat; }
#define lcd_bat_full_clr()    { lcd0 &= ~lcd_bat_full; }
#define lcd_colon_clr()     { lcd2 &= ~lcd_colon; }
#define lcd_am_clr()        { lcd8 &= ~lcd_am; }   //AM
#define lcd_pm_clr()        { lcd8 &= ~lcd_pm; }   //PM
#define lcd_timedash_clr()  { lcd4 &= ~lcd_timedash; }   //time - sign
#define lcd_point_clr()     { lcd12 &= ~lcd_point; }
#define lcd_smileface_clr() { lcd9 &= ~lcd_smileface; }
#define lcd_forehead_clr()  { lcd9 &= ~lcd_forehead; }
#define lcd_obj_clr()       { lcd9 &= ~lcd_obj; }
#define lcd_unit_c_clr()     { lcd16 &= 0x0A; }
#define lcd_unit_f_clr()     { lcd16 &= 0x09; }
//#define lcd_tempsign_clr()    { lcd6 &= ~lcd_tempsign; }
#define lcd_ble_clr()    { lcd6 &= ~lcd_ble; }

//消隐指定lcd图标
#define lcd_colon_xor()     { lcd2 ^= lcd_colon; }
#define lcd_ble_xor()      { lcd6 ^= lcd_ble; }
#define lcd_bat_xor()     { lcd8 ^= lcd_bat; }

extern uint16 __ROM	DispTable[];

void Lcd_Init(void);
void Disp_Version(uint16 num);
void Disp_Code(uint16 num);
void Clr_Disp(void);
void Clr_Disp888(void);
void Disp_All(void);
void Disp_Unit(void);
void Disp_LowBat(void);
void Disp_BadFace(void);
void Disp_SmileFace(void);
void Disp_ModeSign(void);
void Clr_ModeSign(void);
void Disp_ModeSign(void);
void Disp_VoiceSign(void);
void Disp_OFF(void);
void Disp_On(void);
void Disp_Lo(void);
void Disp_Hi(void);
void Disp_Ready(void);
void Disp_Null(void);
void Disp_ErN(uint8 num);
void Disp_ErrMsg(void);
void Disp_CAL(void);
void Disp_Ab(void);
void Disp_JLI(void);
void Disp_PAS(void);
void Disp_Err(void);
void Disp_Debug1(void);
void Disp_Debug2(void);
void Disp_DebugPASn(uint8 num);
void Disp_12H(void);
void Disp_24H(void);
void Disp_Ch(void);
void Disp_En(void);
void Disp_Table1(void);
void Disp_Table2(void);
void Disp_Temp(bit Point, bit High, bit Unit, int16 Temp);
void Disp_Ntc(uint16 Temp);
void Disp_Time( bit F_time, bit F_Format, uint8 left, uint8 right);
void Disp_Year(uint16 L_buf);
void Clr_SetTime(uint8 L_Blink);
// void Disp_Testing(void);
void Disp_Dis_err(uint8 num);                                   //显示距离错误 0-5
void Disp_Text_num(uint16  num);                                 //显示一个测试数值
#endif
/*************************************************************************/