/* -*-C-*-
*******************************************************************************
* ALTOBEAM
* Reproduction and Communication of this document is strictly prohibited
* unless specifically authorized in writing by ALTOBEAM
******************************************************************************/
#include "pwm.h" 
#include "os_api.h" 
#include "gpio.h"
#include "app_AT_cmd.h"

/*frequency dividing ratio */
static u32 freq_ratio[12] = {PWM_APB_TIME/10000,PWM_APB_TIME/10000,PWM_APB_TIME/10000,PWM_APB_TIME/10000,
							 PWM_APB_TIME/10000,PWM_APB_TIME/10000,PWM_APB_TIME/10000,PWM_APB_TIME/10000,
							 PWM_APB_TIME/10000,PWM_APB_TIME/10000,PWM_APB_TIME/10000,PWM_APB_TIME/10000,//default 10K
							 };

static u32 pwm_mask=0;
static u8  malloc_pwm_id[PWM_PIN_NUM] = {PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,
										 PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,
										 PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,
										 PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,
										 PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,PWM_NUM,
										 PWM_NUM,PWM_NUM};

/*
 *
	GPIO        0 1 2 3 4 5 6 7 8 9 16 17 18 19 20 21 22 23 24 25...
	PWM channel 0 1 2 3 4 5 6 7 8 9 10 11            malloc
	return           -1: GPIO 
	            PWM_NUM: malloc fail
	            malloc PWM channel num
*
*/
u8 pwm_alloc(u16 pin)
{
	u8 channel = PWM_NUM;

	if(pin >= PWM_PIN_NUM){
		iot_printf(" Error Input Pin %d is illegal\n",pin);
		return PWM_NUM;
	}
	if((pin >= GPIO10 && pin <= GPIO15) || (pin == GPIO26) || (pin >= GPIO37 && pin <= GPIO39)){
		iot_printf(" gpio %d non-supported PWM\n",pin);
		return PWM_NUM;
	}

	if(malloc_pwm_id[pin] != PWM_NUM){
		iot_printf(" gpio %d already malloc pwm channel %d\n", pin ,malloc_pwm_id[pin]);
		return malloc_pwm_id[pin];
	}
	
	if(pwm_channel_mask(pin) == 1){
		iot_printf(" gpio %d malloc pwm channel fail---\n",pin);
		return PWM_NUM;
	}

	if(pin <= GPIO17){
		if(pin == GPIO16 || pin == GPIO17){
			channel = pin-GPIO6;
		}
		else{
			channel = pin;
		}
	}else{
		for(channel = 0; channel < PWM_NUM; channel++){
			if((pwm_mask & BIT(channel))==0){
				if(pin>=GPIO18 && pin<GPIO26){
					HW_WRITE_REG_BIT(0x1740005c,(pin -GPIO18)*4+3,(pin -GPIO18)*4,channel);
				}
				else if(pin>=GPIO27 && pin<GPIO35){
					HW_WRITE_REG_BIT(0x17400060,(pin -GPIO27)*4+3,(pin -GPIO27)*4,channel);
				}
				else if(pin>=GPIO35 && pin<GPIO37){
					HW_WRITE_REG_BIT(0x1740008c,(pin -GPIO35)*4+3,(pin -GPIO35)*4,channel);
				}
				else if (pin>=GPIO40){
					HW_WRITE_REG_BIT(0x1740008c,(pin -GPIO40)*4+11,(pin -GPIO40)*4+8,channel);
				}
				else{
					return PWM_NUM;
				}
				break;
			}
	   }
	}
	if(channel != PWM_NUM){
		pwm_mask |= BIT(channel);
		malloc_pwm_id[pin] = channel;
		gpio_set_pin_func(pin,PWM_FUNC);
		iot_printf(" gpio %d malloc pwm channel %d\n",pin,channel);
	}else{
		iot_printf(" gpio %d malloc pwm channel fail\n",pin);
	}

	return channel;
}

void pwm_free(u8 channel)
{
	pwm_mask &= ~BIT(channel);
	
	iot_printf("pwm_mask %d\n",pwm_mask);
}

/*
return 0 GPIO no mask
return 1 GPIO mask
*/
u8 pwm_channel_mask(u8 pin)
{
	int channel;
	if(pin >= PWM_PIN_NUM){
		iot_printf(" Error Input Pin %d is illegal\n",pin);
		return PWM_NUM;
	}
	if((pin >= GPIO10 && pin <= GPIO15) || (pin == GPIO26) || (pin >= GPIO37 && pin <= GPIO39)){
		iot_printf(" Error gpio %d non-supported PWM\n",pin);
		return PWM_NUM;
	}
	if(pin<=GPIO17){
		if(pin == GPIO16 || pin == GPIO17){
			channel = pin-GPIO6;
		}else{
			channel = pin;
		}
	}else{
		channel = malloc_pwm_id[pin];
	}
	u8 mask = (pwm_mask & BIT(channel))>>channel;
	return mask;
}

u8 pwm_set_clock_source(u16 pin, BOOL clock_source)
{
	int channel;
	
	if(pin >= PWM_PIN_NUM){
		return PWM_NUM;
	}
	if((pin >= GPIO10 && pin <= GPIO15) || (pin == GPIO26) || (pin >= GPIO37 && pin <= GPIO39)){
		iot_printf(" gpio %d non-supported PWM\n",pin);
		return PWM_NUM;
	}
	if(malloc_pwm_id[pin] == PWM_NUM){
		return PWM_NUM;
	}
	// if (!clock_source){
	// 	iot_printf("not support 32k source\n");
	// 	return PWM_NUM;
	// }

	channel = malloc_pwm_id[pin];

	HAL_SET_PWM_CLOCK(channel,clock_source);
	return channel;
}

/*
 * get clock source Hz
 */
u32 pwm_get_clock_source(u16 pin)
{
	u32 clock=0;
	int channel;
	
	if(pin >= PWM_PIN_NUM){
		iot_printf(" Error Input Pin %d is illegal\n",pin);
		return PWM_NUM;
	}
	if((pin >= GPIO10 && pin <= GPIO15) || (pin == GPIO26) || (pin >= GPIO37 && pin <= GPIO39)){
		iot_printf(" gpio %d non-supported PWM\n",pin);
		return PWM_NUM;
	}
	if(malloc_pwm_id[pin] == PWM_NUM){
		return PWM_NUM;
	}

	#if 0
	channel = malloc_pwm_id[pin];
	
	HAL_GET_PWM_CLOCK(channel,clock);
	clock &= 0x8;
    if(clock == 0x8)
    {
    	clock = 40000000;
    }
    else
    {
    	clock = 32000;
    }
	#else
	clock = 40000000;
	#endif

    return clock;
	
}


int pwm_set_freq(u16 pin, u32 freq)
{
	u32 input_clock;
	int channel;
	if(pin >= PWM_PIN_NUM){
		iot_printf(" Error Input Pin %d is illegal\n",pin);
		return PWM_NUM;
	}
	if((pin >= GPIO10 && pin <= GPIO15) || (pin == GPIO26) || (pin >= GPIO37 && pin <= GPIO39)){
		iot_printf(" gpio %d non-supported PWM\n",pin);
		return PWM_NUM;
	}
	if(malloc_pwm_id[pin] == PWM_NUM){
		return PWM_NUM;
	}

	channel = malloc_pwm_id[pin];

	if(freq < 650)
	{
		pwm_set_clock_source(pin, false);
		input_clock = 32000;
		iot_printf("PWM clock source: external\n");
	}else
	{
		pwm_set_clock_source(pin, true);
		input_clock = 40000000;
		iot_printf("PWM clock source: internal\n");
	}

	//input_clock = pwm_get_clock_source(pin);

	if((freq ==0) || (freq > 20*MHz))
	{
		iot_printf("pwm prequency error \n");
		return PWM_NUM;
	}
	else
	{
		freq_ratio[channel] = input_clock/freq;
		iot_printf("freq_ratio[%d] = %d\n",channel,freq_ratio[channel]);
	}
	return 0;
}


u32 pwm_get_freq(u16 pin)
{
	u32 freq;
	u32 input_clock;
	int channel;
	if(pin >= PWM_PIN_NUM){
		iot_printf(" Error Input Pin %d is illegal\n",pin);
		return PWM_NUM;
	}
	if((pin >= GPIO10 && pin <= GPIO15) || (pin == GPIO26) || (pin >= GPIO37 && pin <= GPIO39)){
		iot_printf(" gpio %d non-supported PWM\n",pin);
		return PWM_NUM;
	}
	if(malloc_pwm_id[pin] == PWM_NUM){
		return PWM_NUM;
	}

	channel = malloc_pwm_id[pin];

	input_clock = pwm_get_clock_source(pin);

	freq = input_clock/freq_ratio[channel];
	return freq;
}


int pwm_set_duty(u16 pin,u32 duty)
{
	u16 hight,low;

	int channel;
	if(pin >= PWM_PIN_NUM){
		iot_printf(" Error Input Pin %d is illegal\n",pin);
		return PWM_NUM;
	}
	if((pin >= GPIO10 && pin <= GPIO15) || (pin == GPIO26) || (pin >= GPIO37 && pin <= GPIO39)){
		iot_printf(" gpio %d non-supported PWM\n",pin);
		return PWM_NUM;
	}

	if(malloc_pwm_id[pin] == PWM_NUM){
		return PWM_NUM;
	}

	channel = malloc_pwm_id[pin];

	u32 pwm_freq = pwm_get_freq(pin);

	u8 num = channel;
	if(duty > pwm_freq)
	{
		iot_printf("pwm duty cycle error duty[%d]>%d \n",duty,pwm_freq);
		return PWM_NUM;
	}

	if(duty == 0)
	{
		hight = duty;
	}
	else
	{   //pwm_freq= input_clock/freq_ratio[channel];=input_clock/(input_clock/freq)=freq
		//hight = (duty*freq_ratio[num]*freq_ratio[channel] / inputclock)
		hight = (duty*freq_ratio[num]/pwm_freq) - 1;// = (duty*(input_clock/pwm_freq)/pwm_freq)=duty/input_clock
	}

	if(duty == pwm_freq)
	{
		low = 0;
	}
	else
	{
		low = (((pwm_freq - duty)*freq_ratio[num])/pwm_freq) - 1;
	}

	if(channel <= 3)
	{
		HAL_PWM1_SET_PERIOD(channel,hight<<16|low);
	}
	else if((channel >= 4)&&(channel <= 7))
	{
		channel -= 4;
		HAL_PWM2_SET_PERIOD(channel,hight<<16|low);
	}
	else if((channel >= 8)&&(channel <= 11))
	{
		channel -= 8;
		HAL_PWM3_SET_PERIOD(channel,hight<<16|low);
	}
	pwm_enable(pin);
	return channel;
}


int pwm_enable(u16 pin)
{
	int channel;
	if(pin >= PWM_PIN_NUM){
		iot_printf(" Error Input Pin %d is illegal\n",pin);
		return PWM_NUM;
	}
	if((pin >= GPIO10 && pin <= GPIO15) || (pin == GPIO26) || (pin >= GPIO37 && pin <= GPIO39)){
		iot_printf(" gpio %d non-supported PWM\n",pin);
		return PWM_NUM;
	}
	if(malloc_pwm_id[pin] == PWM_NUM){
		iot_printf(" gpio %d non-mask PWM\n",pin);
		return PWM_NUM;
	}

	channel = malloc_pwm_id[pin];
	
	if(channel <= 3)
	{
		HAL_PWM1_START(channel);
	}
	else if((channel >= 4)&&(channel <= 7))
	{
		channel -= 4;
		HAL_PWM2_START(channel);
	}
	else if((channel >= 8)&&(channel <= 11))
	{
		channel -= 8;
		HAL_PWM3_START(channel);
	}
	return 0;
}


void pwm_disable(u16 pin)
{
	pwm_stop(pin);
}

#if 0    //used for PWM PIN debug.
void pwm_dump_pin(u16 pin)
{
    u8 channel;     
    u8 i;
    u32 reg5c, reg60, reg8c;
    if(malloc_pwm_id[pin] == PWM_NUM){
		iot_printf(" gpio %d non-mask PWM\n",pin);	
    }else{    
      channel = malloc_pwm_id[pin];
      iot_printf(" gpio %d mask PWM channel:%d\n",pin, channel);	
    }
    iot_printf("TM1_CHEN:0x%x[0-3] TM2_CHNEN:0x%x[4-7] TM3_CHEN:0x%x[8-11] bit3_7_11_15\n",  inw(TM1_CHNEN),  inw(TM2_CHNEN),inw(TM3_CHNEN));  
    reg5c = HW_READ_REG(0x1740005c);
    reg60 = HW_READ_REG(0x17400060);
    reg8c = HW_READ_REG(0x1740008c);
    iot_printf("reg5c:0x%x reg60:0x%x reg8c:0x%x\n", reg5c, reg60, reg8c);
    for(i = 0; i< 36; i++)
    {
      if(malloc_pwm_id[i] != PWM_NUM){
             iot_printf("%d:0x%x ",i, malloc_pwm_id[i]); 
       }
    }
    iot_printf("\n");
}
#endif


void pwm_start(u16 pin,u16 PWM16_Hi,u16 PWM16_Lo)
{
    int channel;
	u32 period;
	if(pin >= PWM_PIN_NUM){
		iot_printf("pwm_start Error Pin %d \n",pin);
		return ;
	}
	if((pin >= GPIO10 && pin <= GPIO15) || (pin == GPIO26) || (pin >= GPIO37 && pin <= GPIO39)){
		iot_printf("pwm_start gpio %d non-supported PWM\n",pin);
		return;
	}
	if(malloc_pwm_id[pin] == PWM_NUM){
		iot_printf("pwm_start gpio %d ERR\n",pin);
		return;
	}

	channel = malloc_pwm_id[pin];
	period = freq_ratio[channel];
	
	//iot_printf("pwm_start chan %d\n",channel);
	if((PWM16_Hi+ PWM16_Lo) > (PWM_APB_TIME/period))
	{
		iot_printf("pwm_start duty cycle error \n");
		return;
	}
	u16 hight,low;
	//iot_printf("period = %d\n",period);
	//iot_printf("PWM_Hi = 0x%x ,PWM16_Lo = 0x%x\n",PWM16_Hi,PWM16_Lo);
	if(PWM16_Hi == 0)
	{
		hight = PWM16_Hi;
	}
	else
	{
		hight = (PWM16_Hi*period/(PWM16_Hi + PWM16_Lo)) - 1;
	}

	if(PWM16_Lo == 0)
	{
		low = PWM16_Lo;
	}
	else
	{
		low = (PWM16_Lo*period/(PWM16_Hi + PWM16_Lo)) - 1 ;
	}

	//iot_printf("PWM_Hi = 0x%x ,PWM16_Lo = 0x%x ++++\n",hight,low);

	if(channel <= 3){
		if(hight==0){
			HAL_PWM1_PARK(channel,0);
			HAL_PWM1_STOP(channel);
		}
		else if(low==0){
			HAL_PWM1_PARK(channel,TM_CTRL_PWMPARK);
			HAL_PWM1_STOP(channel);
		}
		else{
			HAL_PWM1_STOP(channel);
			HAL_PWM1_SET_PERIOD(channel,hight<<16|low);
			HAL_PWM1_START(channel);
		}
	}
	else if((channel >= 4)&&(channel <= 7)){
		channel -= 4;
		if(hight==0){
			HAL_PWM2_PARK(channel,0);
			HAL_PWM2_STOP(channel);
		}
		else if(low==0){
			HAL_PWM2_PARK(channel,TM_CTRL_PWMPARK);
			HAL_PWM2_STOP(channel);
		}
		else{
			HAL_PWM2_STOP(channel);
			HAL_PWM2_SET_PERIOD(channel,hight<<16|low);
			HAL_PWM2_START(channel);
		}
	}
	else if((channel >= 8)&&(channel <= 11)){
		channel -= 8;
		if(hight==0){
			HAL_PWM3_PARK(channel,0);
			HAL_PWM3_STOP(channel);
		}
		else if(low==0){
			HAL_PWM3_PARK(channel,TM_CTRL_PWMPARK);
			HAL_PWM3_STOP(channel);
		}
		else{
			HAL_PWM3_STOP(channel);
			HAL_PWM3_SET_PERIOD(channel,hight<<16|low);
			HAL_PWM3_START(channel);
		}
	}
}


void pwm_stop(u16 pin)
{	
    int channel;
	if(pin >= PWM_PIN_NUM){
		iot_printf(" Error Input Pin %d is illegal\n",pin);
		return;
	}
	if((pin >= GPIO10 && pin <= GPIO15) || (pin == GPIO26) || (pin >= GPIO37 && pin <= GPIO39)){
		iot_printf(" gpio %d non-supported PWM\n",pin);
		return;
	}
	if(malloc_pwm_id[pin] == PWM_NUM){
		iot_printf(" gpio %d non-mask PWM\n",pin);
		return;
	}

	channel = malloc_pwm_id[pin];

	pwm_free(channel);
	malloc_pwm_id[pin] = PWM_NUM;

	if(channel <= 3){
		HAL_PWM1_PARK(channel,0);
		HAL_PWM1_STOP(channel);
	}
	else if((channel >= 4)&&(channel <= 7)){
		channel -= 4;
		HAL_PWM2_PARK(channel,0);
		HAL_PWM2_STOP(channel);
	}
	else if((channel >= 8)&&(channel <= 11)){
		channel -= 8;
		HAL_PWM3_PARK(channel,0);
		HAL_PWM3_STOP(channel);
	}
}


//#define pwm_test 1
#ifdef pwm_test
void pwm_test_case0()
{
	u8 channel;
	u32 clock_source;
	
	channel = pwm_alloc(GPIO1);
	if(channel!=PWM_NUM){
		pwm_set_clock_source(GPIO1,true);
		clock_source = pwm_get_clock_source(GPIO1);
		
		iot_printf("pwm channel %d clock_source 0x%x\n",channel,clock_source);
		
		pwm_set_freq(GPIO1,1000000);
		pwm_set_duty(GPIO1,500000);
	}
	lmac_Wait(5000000);

	pwm_disable(GPIO1);
}

void pwm_test_case1(){

	u8 channel;
	u32 clock_source;

	channel = pwm_alloc(GPIO18);
	if(channel!=PWM_NUM){
		pwm_set_clock_source(GPIO18,true);
		clock_source = pwm_get_clock_source(GPIO18);

		//iot_printf("pwm channel %d clock_source 0x%x\n",channel,clock_source);

		pwm_set_freq(GPIO18,1000000);
		pwm_set_duty(GPIO18,500000);
	}
	lmac_Wait(5000000);

	pwm_disable(GPIO18);
}
#endif
