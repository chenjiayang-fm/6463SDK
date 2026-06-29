#ifndef USER_SNTP_
#define USER_SNTP_






FLASH_FUNC u8 GetWeekDay(char *weekday,char *cweekday);
FLASH_FUNC u8 GetMonth(char *Month,char *cMonth);

FLASH_FUNC char * get_current_time(u8 *uWeekday,u8 *uMonth,char *UtcTime);

FLASH_FUNC void user_sntp_init();
FLASH_FUNC void sntp_system_thread(void);










#endif
