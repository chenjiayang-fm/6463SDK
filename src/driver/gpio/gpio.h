#ifndef __GPIO_H
#define __GPIO_H

#define IRQ_GPIO_VECTOR		DEV_INT_NUM_GPIO
#ifndef GPIO_BASE_ADDRESS
#define CPE_GPIO_BASE		(APB_BRG_ADDRESS+0x800000)
#else
#define CPE_GPIO_BASE		GPIO_BASE_ADDRESS
#endif

#define GPIO_CHANNEL_MAX	41

/*GPIO channel direction.*/
#define GPIO_DIR_INPUT		0x00
#define GPIO_DIR_OUTPUT		0x01

/*GPIO pull control*/
#define GPIO_PULL_UP		0x01
#define GPIO_PULL_DOWN		0x00

/*GPIO de-bounce clock source selection. Select pclk (the faster clock) as de-bounce clock source would shorten the de-bounce latency.*/
#define ATCGPIO100_DB_EXTCLK	(0U << 31)
#define ATCGPIO100_DB_PCLK		(1U << 31)

/*Channel n interrupt mode.*/
#define ATCGPIO100_INTR_MODE_HIGH_LEVEL		((UINT32)0x2)
#define ATCGPIO100_INTR_MODE_LOW_LEVEL		((UINT32)0x3)
#define ATCGPIO100_INTR_MODE_FALLING_EDGE	((UINT32)0x5)
#define ATCGPIO100_INTR_MODE_RISING_EDGE	((UINT32)0x6)
#define ATCGPIO100_INTR_MODE_DUAL_EDGE		((UINT32)0x7)

enum gpio_int_mode
{
	GPIO_INT_HIGH_LEVEL		= 0x02,
	GPIO_INT_LOW_LEVEL		= 0x03,
	GPIO_INT_NEGATIVE_EDGE	= 0x05,
	GPIO_INT_POSITIVE_EDGE 	= 0x06,
	GPIO_INT_DUAL_EDGE		= 0x07
};

typedef void (*gpio_handler_p)(UINT32 channel_no);

typedef struct atcgpio100_reg_t
{
	volatile UINT32 ver;			// ID and revision register
	volatile UINT32 reserved_4;		// reserved register
	volatile UINT32 reserved_8;		// reserved register
	volatile UINT32 reserved_c;		// reserved register
	volatile UINT32 cfg;			// GPIO configuration register
	volatile UINT32 reserved_14;	// reserved register
	volatile UINT32 reserved_18;	// reserved register
	volatile UINT32 reserved_1c;	// reserved register

	volatile UINT32 din;			//20 GPIO Channel Data In register
	volatile UINT32 dout;			//24 GPIO Channel Data Out register
	volatile UINT32 dir0;			//28 GPIO Channel Direction register //in HeraA output: ARESB reseved
	volatile UINT32 do0;			//2c GPIO Channel Data Out Set 0 register
	volatile UINT32 do1;			//30 GPIO Channel Data Out Set 1 register
	volatile UINT32 dir1;			//34 GPIO Channel Direction register //HeraA: 1:input; ARESB[0:out, 1:input]
	volatile UINT32 reserved_38;	// reserved register
	volatile UINT32 reserved_3c;	// reserved register
	volatile UINT32 PullEn;			// GPIO Channel Pull Enable register
	volatile UINT32 PullMode;		// GPIO Channel Pull Mode register
	volatile UINT32 reserved_48;	// reserved register
	volatile UINT32 reserved_4c;	// reserved register
	volatile UINT32 IntrEn;			// GPIO Channel Interrupt Enable register
	volatile UINT32 IntrMode0;		// GPIO Channel Interrupt Mode register 0
	volatile UINT32 IntrMode1;		// GPIO Channel Interrupt Mode register 1
	volatile UINT32 IntrMode2;		// GPIO Channel Interrupt Mode register 2
	volatile UINT32 IntrMode3;		// GPIO Channel Interrupt Mode register 3
	volatile UINT32 IntrSt;			// GPIO Channel Interrupt Status register
	volatile UINT32 reserved_68;	// reserved register
	volatile UINT32 reserved_6c;	// reserved register
	volatile UINT32 DBEn;			// GPIO Channel Debounce Enable register
	volatile UINT32 DBCtrl;			// GPIO Channel Debounce Control register
	volatile UINT32 reserved_78;	// reserved register
	volatile UINT32 reserved_7c;	// reserved register

	volatile UINT32 G2ver;			// ID and revision register
	volatile UINT32 G2reserved_4;	// reserved register
	volatile UINT32 G2reserved_8;	// reserved register
	volatile UINT32 G2reserved_c;	// reserved register
	volatile UINT32 G2cfg;			// GPIO configuration register
	volatile UINT32 G2reserved_14;	// reserved register
	volatile UINT32 G2reserved_18;	// reserved register
	volatile UINT32 G2reserved_1c;	// reserved register

	volatile UINT32 G2din;			// GPIO Channel Data In register  //0xa0, bit32-bit64 group2  gpio
	volatile UINT32 G2dout;			// GPIO Channel Data Out register  //a4
	volatile UINT32 G2dir0;			// GPIO Channel Direction register   //a8
	volatile UINT32 G2do0;			// GPIO Channel Data Out Set 0 register
	volatile UINT32 G2do1;			// GPIO Channel Data Out Set 1 register
	volatile UINT32 G2dir1;			// reserved register
	volatile UINT32 G2reserved_38;	// reserved register
	volatile UINT32 G2reserved_3c;	// reserved register
	volatile UINT32 G2PullEn;		// GPIO Channel Pull Enable register
	volatile UINT32 G2PullMode;		// GPIO Channel Pull Mode register
	volatile UINT32 G2reserved_48;	// reserved register
	volatile UINT32 G2reserved_4c;	// reserved register
	volatile UINT32 G2IntrEn;		// GPIO Channel Interrupt Enable register   //0xD0
	volatile UINT32 IntrMode4;		// GPIO Channel Interrupt Mode register 0   bit32-bit64 group2  gpio
	volatile UINT32 IntrMode5;		// GPIO Channel Interrupt Mode register 1
	volatile UINT32 IntrMode6;		// GPIO Channel Interrupt Mode register 2
	volatile UINT32 IntrMode7;		// GPIO Channel Interrupt Mode register 3
	volatile UINT32 G2IntrSt;		// GPIO Channel Interrupt Status register
	volatile UINT32 G2reserved_68;	// reserved register
	volatile UINT32 G2reserved_6c;	// reserved register
	volatile UINT32 G2DBEn;			// GPIO Channel Debounce Enable register
	volatile UINT32 G2DBCtrl;		// GPIO Channel Debounce Control register
	volatile UINT32 G2reserved_78;	// reserved register
	volatile UINT32 G2reserved_7c;	// reserved register
} atcgpio100_reg_s, *atcgpio100_reg_p;

//internel_gpio_id
#define GPIO0    0
#define GPIO1    1
#define GPIO2    2
#define GPIO3    3
#define GPIO4    4  //SDIO_DAT2
#define GPIO5    5  //SDIO_DAT3
#define GPIO6    6  //SDIO_CMD
#define GPIO7    7  //SDIO_CLK
#define GPIO8    8  //SDIO_DAT0
#define GPIO9    9  //SDIO_DAT1
#define GPIO10   10 //FLASH_MOSI
#define GPIO11   11 //FLASH_CLK
#define GPIO12   12 //FLASH_HOLD
#define GPIO13   13 //FLASH_WP
#define GPIO14   14 //FLASH_MISO
#define GPIO15   15 //FLASH_CS
#define GPIO16   16
#define GPIO17   17
#define GPIO18   18
#define GPIO19   19
#define GPIO20   20
#define GPIO21   21
#define GPIO22   22
#define GPIO23   23
#define GPIO24   24 //I2C_SDA
#define GPIO25   25 //I2C_SCL
#define GPIO26   26 //BOOT_SEL
#define GPIO27   27
#define GPIO28   28
#define GPIO29   29
#define GPIO30   30
#define GPIO31   31
#define GPIO32   32
#define GPIO33   33
#define GPIO34   34
#define GPIO35   35//MEAS1-ONLY-USED
#define GPIO36   36//MEAS2-ONLY-USED
#define GPIO37   37//DEEP_SLEEP0
#define GPIO38   38//DEEP_SLEEP1
#define GPIO39   39//DEEP_SLEEP2
#define GPIO40   40//MEAS3-ONLY-USED
#define GPIO41   41//MEAS4-ONLY-USED

//wakeup id-->internal gpio
#define WK_GPIO_0   0
#define WK_GPIO_1   1
#define WK_GPIO_2   2
#define WK_GPIO_3   3
#define WK_GPIO_4   4//SDIO_DAT2
#define WK_GPIO_5   5//SDIO_DAT3
#define WK_GPIO_6   6//SDIO_CMD
#define WK_GPIO_7   7//SDIO_CLK
#define WK_GPIO_8   8//SDIO_DAT0
#define WK_GPIO_9   9//SDIO_DAT1
#define WK_GPIO_10  16
#define WK_GPIO_11  17
#define WK_GPIO_12  18
#define WK_GPIO_13  19
#define WK_GPIO_14  20
#define WK_GPIO_15  21
#define WK_GPIO_16  22
#define WK_GPIO_17  23
#define WK_GPIO_18  24//I2C_SDA
#define WK_GPIO_19  25//I2C_SCL
#define WK_GPIO_20  27
#define WK_GPIO_21  28
#define WK_GPIO_22  29
#define WK_GPIO_23  30
#define WK_GPIO_24  31
#define WK_GPIO_25  32
#define WK_GPIO_26  33
#define WK_GPIO_27  34
#define WK_GPIO_28  37
#define WK_GPIO_29  38
#define WK_GPIO_30  39

#define GPIO_WKID_INVALID  0xff

enum io_func
{
	SDIO_FUNC = 0x01,
	SPI1_FUNC = 0x02,
	SPI2_FUNC = 0x03,
	SPI3_FUNC = 0x04,
	UART_QUAD_FUNC = 0x05,
	UART_FUNC = 0x06,
	TEST_FUNC = 0x07,
	I2C_DEBUGGER_FUNC = 0x08,
	GPIO_FUNC = 0x09,
	PWM_FUNC  = 0x0a,
	PA_FUNC   = 0x0b,
	I2C_FUNC  = 0x0c,
	I2S_FUNC  = 0x0d,
	JTAG_FUNC = 0x0e,
	DEBUG_BUS_FUNC = 0x0f,
};

enum driver_capability
{
	STRENGTH_LOWEST, //0== 4.7mA
	STRENGTH_LOWE,   //1== 9.4mA
	STRENGTH_HIGH,   //2==14.1mA
	STRENGTH_HIGHEST //3==18.8mA
};

enum pin_pull
{
	PIN_NO_PULL,
	PIN_PULL_UP,
	PIN_PULL_DOWN,
	PIN_PULL_UP_DOWN
};

extern const u8 internel_gpio_map_wkid[];
extern const u8 wkid_map_internal_gpio[];

static u8 gpio_internel2wkup_id(u8 internel_id)
{
	if (internel_id > GPIO_CHANNEL_MAX)
	{
		return GPIO_WKID_INVALID;
	}
	return internel_gpio_map_wkid[internel_id];
}
static u8 gpio_wkup_id2internal_id(u8 wkup_id)
{
	if (wkup_id > 30)
	{
		return GPIO_WKID_INVALID;
	}
	return wkid_map_internal_gpio[wkup_id];
}
static u8 gpio_custom2internal_id(u8 custom_id)
{
	return custom_id;
}

extern void gpio_init(void);
extern void gpio_input_config(UINT32 channel_no);
extern void gpio_output_config(UINT32 channel_no);
extern void gpio_pull_value(UINT32 channel_no,bool value);
extern bool gpio_input_value(UINT32 channel_no);
extern void gpio_toggle_value(UINT32 channel_no);
extern void gpio_output_value(UINT32 channel_no,bool value);
extern void gpio_interrupt_config(UINT32 channel_no,enum gpio_int_mode int_mode,void *pCallback);
extern void gpio_debounce_config(UINT32 channel_no, UINT32 DBPreScale);
extern void gpio_interrupt_disable(UINT32 channel_no);
extern void gpio_interrupt_enable(UINT32 channel_no);
extern unsigned char  get_gpio_output_value(unsigned char channel_no);
extern unsigned char  get_gpio_dir_value(unsigned char channel_no);
extern unsigned char  get_gpio_pull_value(unsigned char channel_no);
extern int gpio_set_pin_func(int pin,enum io_func func);
extern int gpio_set_pin_driver_capability(int pin,enum driver_capability capability);
extern int gpio_set_pin_pull(int pin, enum pin_pull pull);

#endif // __GPIO_H
