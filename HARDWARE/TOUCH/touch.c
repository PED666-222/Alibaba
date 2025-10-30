/*
1.电阻屏一定要接5V

2.电阻屏校准参数：xfac=0.091384 yfac=-0.139905 xoff=-22 yoff=535
该校准参数通过4点校正得出
*/



#include "includes.h"


static float xfac = 0.091384;
static float yfac = -0.139905;
static short xoff = -22;
static short yoff = 535;



static void tp_write_byte(uint8_t num);   
static uint16_t tp_read_ad(uint8_t CMD);	
static uint16_t tp_read_x_or_y(uint8_t xy);

static uint8_t tp_read_xy2(uint16_t *x,uint16_t *y) ;

uint16_t g_tp_x=0,g_tp_y=0;

		
//默认为touchtype=0的数据.
uint8_t CMD_RDX=0XD0;
uint8_t CMD_RDY=0X90;

/*****************************************************************************
 * @name       :void tp_write_byte(uint8_t num)   
 * @date       :2018-08-09 
 * @function   :Write a byte data to the touch screen IC with SPI bus
 * @parameters :num:Data to be written
 * @retvalue   :None
******************************************************************************/  	 			    					   
static void tp_write_byte(uint8_t num)    
{  
	uint8_t count=0;   
	for(count=0;count<8;count++)  
	{ 	  
		if(num&0x80)TDIN=1;  
		else TDIN=0;   
		num<<=1;    
		TCLK=0; 	 
		delay_us(1);
		TCLK=1;		//上升沿有效	    
		delay_us(1);
	}		 			    
}

/*****************************************************************************
 * @name       :uint16_t tp_read_ad(uint8_t CMD)	  
 * @date       :2018-08-09 
 * @function   :Reading adc values from touch screen IC with SPI bus
 * @parameters :CMD:Read command,0xD0 for x,0x90 for y
 * @retvalue   :Read data
******************************************************************************/    
static uint16_t tp_read_ad(uint8_t CMD)	  
{ 	 
	uint8_t count=0; 	  
	uint16_t Num=0; 
	TCLK=0;		//先拉低时钟 	 
	TDIN=0; 	//拉低数据线
	TCS=0; 		//选中触摸屏IC
	tp_write_byte(CMD);//发送命令字
	delay_us(6);//ADS7846的转换时间最长为6us
	TCLK=0; 	     	    
	delay_us(1);    	   
	TCLK=1;		//给1个时钟，清除BUSY	    	    
	delay_us(1);    
	TCLK=0; 	     	    
	for(count=0;count<16;count++)//读出16位数据,只有高12位有效 
	{ 				  
		Num<<=1; 	 
		TCLK=0;	//下降沿有效  	    	   
		delay_us(1);    
		TCLK=1;
		if(DOUT)Num++; 		 
	}  	
	Num>>=4;   	//只有高12位有效.
	TCS=1;		//释放片选	 
	return(Num);  
//#endif
}

#define READ_TIMES 5 	//读取次数
#define LOST_VAL 1	  	//丢弃值
/*****************************************************************************
 * @name       :uint16_t tp_read_x_or_y(uint8_t xy)  
 * @date       :2018-08-09 
 * @function   :Read the touch screen coordinates (x or y),
								Read the READ_TIMES secondary data in succession 
								and sort the data in ascending order,
								Then remove the lowest and highest number of LOST_VAL 
								and take the average
 * @parameters :xy:Read command(CMD_RDX/CMD_RDY)
 * @retvalue   :Read data
******************************************************************************/  
static uint16_t tp_read_x_or_y(uint8_t xy)
{
	uint16_t i, j;
	uint16_t buf[READ_TIMES];
	uint16_t sum=0;
	uint16_t temp;
	for(i=0;i<READ_TIMES;i++)buf[i]=tp_read_ad(xy);		 		    
	for(i=0;i<READ_TIMES-1; i++)//排序
	{
		for(j=i+1;j<READ_TIMES;j++)
		{
			if(buf[i]>buf[j])//升序排列
			{
				temp=buf[i];
				buf[i]=buf[j];
				buf[j]=temp;
			}
		}
	}	  
	sum=0;
	for(i=LOST_VAL;i<READ_TIMES-LOST_VAL;i++)sum+=buf[i];
		temp=sum/(READ_TIMES-2*LOST_VAL);
	return temp;   
} 

/*****************************************************************************
 * @name       :uint8_t tp_read_xy(uint16_t *x,uint16_t *y)
 * @date       :2018-08-09 
 * @function   :Read touch screen x and y coordinates,
								The minimum value can not be less than 100
 * @parameters :x:Read x coordinate of the touch screen
								y:Read y coordinate of the touch screen
 * @retvalue   :0-fail,1-success
******************************************************************************/ 
uint8_t tp_read_xy(uint16_t *x,uint16_t *y)
{
	uint16_t xtemp,ytemp;			 	 		  
	xtemp=tp_read_x_or_y(CMD_RDX);
	ytemp=tp_read_x_or_y(CMD_RDY);	  												   
	//if(xtemp<100||ytemp<100)return 0;//读数失败
	*x=xtemp;
	*y=ytemp;
	return 1;//读数成功
}

#define ERR_RANGE 50 //误差范围 
/*****************************************************************************
 * @name       :uint8_t tp_read_xy2(uint16_t *x,uint16_t *y) 
 * @date       :2018-08-09 
 * @function   :Read the touch screen coordinates twice in a row, 
								and the deviation of these two times can not exceed ERR_RANGE, 
								satisfy the condition, then think the reading is correct, 
								otherwise the reading is wrong.
								This function can greatly improve the accuracy.
 * @parameters :x:Read x coordinate of the touch screen
								y:Read y coordinate of the touch screen
 * @retvalue   :0-fail,1-success
******************************************************************************/ 
static uint8_t tp_read_xy2(uint16_t *x,uint16_t *y) 
{
	uint16_t x1,y1;
 	uint16_t x2,y2;
 	uint8_t flag;    
	
    flag=tp_read_xy(&x1,&y1);   
	
    if(flag==0)
		return(0);
    flag=tp_read_xy(&x2,&y2);	
	
    if(flag==0)
		return(0);   
	
    if(((x2<=x1&&x1<x2+ERR_RANGE)||(x1<=x2&&x2<x1+ERR_RANGE))//前后两次采样在+-50内
    &&((y2<=y1&&y1<y2+ERR_RANGE)||(y1<=y2&&y2<y1+ERR_RANGE)))
    {
        *x=(x1+x2)/2;
        *y=(y1+y2)/2;
        return 1;
    }else 
		return 0;	  
} 

uint8_t tp_read(uint16_t *screen_x,uint16_t *screen_y)
{
	
	uint16_t tp_x,tp_y;
	
	if(tp_read_xy2(&tp_x,&tp_y))
	{
		*screen_x=(uint16_t)((float)tp_x*xfac+xoff);
		*screen_y=(uint16_t)((float)tp_y*yfac+yoff);
		
		return 1;
	}

	return 0;
}


void tp_init(void)
{

	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC | RCC_AHB1Periph_GPIOD, ENABLE);
	
	//使能系统配置硬件时钟，说白了就是对系统配置的硬件供电
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);	
	

	// 引脚的配置
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;       // 输入模式
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz; // 速度设置更高
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;   // 不使能上下拉电阻
	GPIO_Init(GPIOD, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_8 | GPIO_Pin_11;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;      // 输出模式
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz; // 速度设置更高
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;     // 推挽输出，Push Pull，使能了PMOS还有NMOS管
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;   // 不使能上下拉电阻
	GPIO_Init(GPIOC, &GPIO_InitStructure);

	
	TCS=1;
	TCLK=1;
	
}


