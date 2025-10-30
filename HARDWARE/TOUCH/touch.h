#ifndef __TOUCH_H__
#define __TOUCH_H__
#include "sys.h"

typedef struct __tp_t
{
	uint16_t x;
	uint16_t y;

}tp_t;	

//与触摸屏芯片连接引脚	   

#define TPEN  		PDin(6)  	//T_PEN
#define DOUT 		PDin(7)   	//T_MISO
#define TDIN 		PCout(6)  	//T_MOSI
#define TCS  		PCout(8)  	//T_CS  
#define TCLK 		PCout(11)  	//T_SCK	  


extern uint16_t g_tp_x,g_tp_y;

extern void tp_init(void);

extern uint8_t tp_read_xy(uint16_t *x,uint16_t *y);
extern uint8_t tp_read(uint16_t *screen_x,uint16_t *screen_y);
 		  
#endif

















