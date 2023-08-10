/**************************************************************************
文件名称：	App_ErrMode.c
说    明：	错误处理模式（应用层）
作    者:	Liaoy
版    本：	V1.0
芯	  片:	SN8P29XX
备    注:
修订记录：
**************************************************************************/
#include "Include.h"

eErrTask eErr_Sta;


//所有状态报错模式
void App_Err(void)
{
    switch( eErr_Sta )
    {
        case Err_init: 
            eErr_Sta = Err_Set;
            break;

        case Err_Set:
            eErr_Sta = Err_Disp;
            if( uStaFlag.bits.LowBat )
            {
                Clr_Disp();
                Auto_TurnOff_Time_Sel();                            
                if(  uSetFlag.bits.VoiceEnable ==1 )
                {
                    #if Have_Voice_Func
                        PlayStatueParam(2 , 0 , 0);
                        PlayStatueParam(1 , Play_Lowbat,0);	
                    #else
                            BZ_Beep125();
                    #endif				
                }                
            }

            if( uErrFlag.bits.Er2 )
            {                
                Auto_TurnOff_Time_Sel();	//关机时间选择
                F_Enter_Get_Ntc = 0;

                if(  uSetFlag.bits.VoiceEnable ==1 )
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
            break;


        case Err_Disp:
            if( uStaFlag.bits.LowBat )
            {
                lcd_bat_en();	//显示低电压符号；
                if ( Port_Test == 0 )
		        {
		        	eSleepTask_Sta = Sleep_false;
		        	eMain_Task = Task_Sleepmode;
                    eErr_Sta = Err_init;
		        }
            }
            else
            {
                if( uErrFlag.g_ErrFlag )
                {
                    Disp_ErrMsg();		//显示错误代码
                    ReadyMode_NtcMeas();
                }
                else if(uErrFlag.bits.Er2==0 )   //ER2恢复
                {
                    eReadyTask_Sta = Ready_WaitReady;
		            eMain_Task = Task_ReadyMode;
                    eErr_Sta = Err_init;
                    F_Disp_Ready = 1;	//便于Er2恢复直接更新显示

                    if(  uSetFlag.bits.VoiceEnable ==1 )
                    {
                        #if Have_Voice_Func
                            PlayStatueParam(2 , 0 , 0);
                            PlayStatueParam(1 , Play_Di,0);
                            //eAMK_PlayStatus = Play_Di;
                        #else
                            BZ_Beep50();
                            BZ_Beep50();		//蜂鸣2声
                        #endif							
                    }			
                }
            }                            
            break;

        default:
            break;
    }
}