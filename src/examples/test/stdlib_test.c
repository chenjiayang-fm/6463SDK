FLASH_FUNC void sys_float_test()
{
	char test_data[]="123.7767";
	char * test_end ;
	double number=0;
	double number2=123.345;
	float number3=123.345;
	float number4=123.345;

	
	test_end = test_data[7];
	number4 = strtod((const char*)test_data, NULL);
	iot_printf("numbereee %.3f,[2]%.3f,[3]%f,[4]%f\n",number4,number3,number2,number);

}