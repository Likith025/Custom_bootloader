/**
 * @file    cmd_extartion.c
 * @brief   Brief description of the file.
 *
 * @details Detailed description of the file.
 *
 * @author  likith
 * @date    02-Oct-2026
 */


/* ------------------------------------------------------------------Includes ------------------------------------------------------------------*/
#include "cmd_extraction.h"
#include "Buffer_handling.h"
#include "BootLoader.h"
#include "usart_tx_service.h"
#include "flash_services.h"
#include "Bootloader_services.h"
#include "Ecal_timer.h"
/*------------------------------------------------------------------ Macros ------------------------------------------------------------------*/
#define FRAME_TIMEOUT_MS   100U
/* ------------------------------------------------------------------ Global variables ------------------------------------------------------------------*/
extern ring_buffer_t rx_buffer;

uint8_t CMD_data;
uint8_t LEN_data;
uint8_t Payload_data[MAX_PAYLOAD_LEN];
uint8_t CRC_data;

uint8_t CRC_cal=0;
Ext_states_e state=SOF_ext;



cmd_pack_t received_cmd;
/*------------------------------------------------------------------ Local / static function prototypes ------------------------------------------------------------------*/
static void send_nack(Cmd_list_e cmd, uint8_t status);
/*------------------------------------------------------------------ Global function  ------------------------------------------------------------------*/
/**
	 * @brief  Brief description of the function.
	 *
	 * @param  parameter Description of parameter.
	 *
	 * @return Description of return value.
	 */
void get_cmd_fields(void)
{
    static uint32_t last_rx_ms;
    static uint8_t  idx;
    uint8_t rx_byte;

    /* abandon a half-received frame if the line went quiet */
    if ((state != SOF_ext) && Ecal_tick_elapsed(last_rx_ms, FRAME_TIMEOUT_MS))
    {
        state = SOF_ext;
        idx   = 0U;
    }

    while (Buffer_pop(&rx_byte))
    {
        last_rx_ms = Ecal_get_tick_ms();

        switch (state)
        {
        case SOF_ext:
            if (rx_byte == SOF_data)
            {
                CRC_cal = 0U;
                state   = Cmd_ext;
            }
            /* anything else: ignore, stay in SOF_ext */
            break;

        case Cmd_ext:
            received_cmd.cmd = (Cmd_list_e)rx_byte;
            CRC_cal ^= rx_byte;
            state = Len_ext;
            break;

        case Len_ext:
            received_cmd.len = rx_byte;
            CRC_cal ^= rx_byte;
            if (received_cmd.len > MAX_PAYLOAD_LEN)
            {
                send_nack(received_cmd.cmd, BL_NACK_INVALID_LEN);
                state = SOF_ext;
                break;
            }
            idx   = 0U;
            state = (received_cmd.len == 0U) ? Check_sum_ext : Payload_ext;
            break;

        case Payload_ext:
            received_cmd.payload[idx++] = rx_byte;
            CRC_cal ^= rx_byte;
            if (idx >= received_cmd.len)
            {
                idx   = 0U;
                state = Check_sum_ext;
            }
            break;

        case Check_sum_ext:
            received_cmd.crc = rx_byte;
            if (received_cmd.crc == CRC_cal)
            {
                dispatch_cmd(&received_cmd);
                last_rx_ms = Ecal_get_tick_ms();   /* erase can take seconds: restart the clock */
            }
            else
            {
                send_nack(received_cmd.cmd, BL_NACK_CHECKSUM);
            }
            state = SOF_ext;
            break;

        default:
            state = SOF_ext;
            idx   = 0U;
            break;
        }
    }
}
/**
	 * @brief  Brief description of the function.
	 *
	 * @param  parameter Description of parameter.
	 *
	 * @return Description of return value.
	 */
void dispatch_cmd(cmd_pack_t *rx_cmd)
{

   switch(rx_cmd->cmd)
   {
   /*
    *  BL_GET_VER      = 0x30,
	  BL_GO_TO_ADDR   =  0x23,
	  BL_FLASH_ERASE  = 0x20 ,
	  BL_MEM_WRITE    = 0x21 ,
	  BL_GET_CRC     =  0x22,
    */
   case BL_GET_VER:
   {
	   get_boot_version(rx_cmd);
	   break;
   }

   case BL_GO_TO_ADDR:
   {
	   reset(rx_cmd);
	   break;
   }
   case BL_FLASH_ERASE:
    {
    	printmsg("received erase cmd\n\r");
//    	for(int i=0;i<10000;i++);
    	erase_flash(rx_cmd);
 	   break;
    }
   case BL_MEM_WRITE:
    {
    	write_flash(rx_cmd);
 	   break;
    }
   case BL_GET_CRC:
    {

 	   break;
    }
   default:
    {

 	   break;
    }

   }
}
/**
	 * @brief  Brief description of the function.
	 *
	 * @param  parameter Description of parameter.
	 *
	 * @return Description of return value.
	 */
static void send_nack(Cmd_list_e cmd, uint8_t status)
{
    response_pack_t res = {0};          /* zero-init: response_len = 0 */
    res.response_cmd    = cmd;
    res.response_status = status;
    send_response(&res);
}
/**
	 * @brief  Brief description of the function.
	 *
	 * @param  parameter Description of parameter.
	 *
	 * @return Description of return value.
	 */

/*------------------------------------------------------------------ Local function  ------------------------------------------------------------------*/
