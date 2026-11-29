/**
 * @file    Bootloader_services.c
 * @brief   Brief description of the file.
 *
 * @details Detailed description of the file.
 *
 * @author  likith
 * @date    02-Oct-2026
 */


/* ------------------------------------------------------------------Includes ------------------------------------------------------------------*/
#include "Bootloader_services.h"
#include "cmd_extraction.h"
#include "usart_tx_service.h"
#include "Ecal_timer.h"

/*------------------------------------------------------------------ Macros ------------------------------------------------------------------*/
#define Bootloader_version 		0x1
#define APP_addr			0x08010000UL
#define Valid_APP_data			0x12345678UL
/* ------------------------------------------------------------------ Global variables ------------------------------------------------------------------*/

/*------------------------------------------------------------------ Local / static function prototypes ------------------------------------------------------------------*/

/*------------------------------------------------------------------ Global function  ------------------------------------------------------------------*/

/**
 * @brief  Brief description of the function.
 *
 * @param  parameter Description of parameter.
 *
 * @return Description of return value.
 */
void get_boot_version( cmd_pack_t* rx_cmd )
{
	response_pack_t boot_version;
	boot_version.response_cmd=rx_cmd->cmd;

	if(rx_cmd->len!=0)
	{
		boot_version.response_status=BL_NACK_INVALID_LEN;
		boot_version.response_len=0x00;
	}
	else
	{
		boot_version.response_status=BL_ACK;
		boot_version.response_len=0x01;
		boot_version.response_payload[0]=Bootloader_version;
	}

	send_response(& boot_version);


}

/**
 * @brief  Brief description of the function.
 *
 * @param  parameter Description of parameter.
 *
 * @return Description of return value.
 */
uint8_t Check_firmware_APP(void)
{
	uint8_t is_app_valid=0;
	uint32_t APP_data=0;
	APP_data=*(uint32_t*)APP_addr;
	if(APP_data==Valid_APP_data)
	{
		is_app_valid=1;
	}
	return is_app_valid;
}


void  reset(cmd_pack_t* rx_cmd)
{	uint16_t count =0;
response_pack_t run_app={0};
run_app.response_cmd=rx_cmd->cmd;
if(rx_cmd->len!=0)
{
	run_app.response_status=BL_NACK_INVALID_LEN;

}
else
{
	run_app.response_status=BL_ACK;
}
send_response(&run_app);
	while(1)
	{
		count++;
	}
}
/*------------------------------------------------------------------ Local function  ------------------------------------------------------------------*/

/**
 * @brief  Brief description of the function.
 *
 * @param  parameter Description of parameter.
 *
 * @return Description of return value.
 */

