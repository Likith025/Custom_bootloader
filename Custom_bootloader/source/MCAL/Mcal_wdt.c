/**
 * @file    Mcal_wdt.c
 * @brief   Brief description of the file.
 *
 * @details Detailed description of the file.
 *
 * @author  likith
 * @date    29-Nov-2026
 */


/* ------------------------------------------------------------------Includes ------------------------------------------------------------------*/
#include "device_headers.h"
#include "Mcal_wdt.h"

/*------------------------------------------------------------------ Macros ------------------------------------------------------------------*/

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

void Init_wdt(void)
{
	Iwdt_config_t wdt_config =
	{
	    .Prescaler = IWDT_PRESCALER_256,
	    .Reload    = 374U
	};

	Iwdt_Init(wdt_config);
}


void wdt_service(void)
{
	Iwdt_Refresh();
}
/*------------------------------------------------------------------ Local function  ------------------------------------------------------------------*/

/**
 * @brief  Brief description of the function.
 *
 * @param  parameter Description of parameter.
 *
 * @return Description of return value.
 */

