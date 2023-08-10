#ifndef _App_ErrMode_H
#define _App_ErrMode_H

//待机模式任务
typedef enum
{
    Err_init = 0,
    Err_Set ,
    Err_Disp
    
} eErrTask;

extern eErrTask eErr_Sta;

void App_Err(void);

#endif