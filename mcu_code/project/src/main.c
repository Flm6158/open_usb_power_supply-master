/**************************************************************************
 * @file main.c
 * @author BryanHe(贺璧) (532352406@qq.com)
 * @brief 
 * @version 0.1
 * @date 2024-02-02
 * 
 * @copyright Copyright (c) 2024
 * 
 *************************************************************************/

/* Includes ------------------------------------------------------------------*/
#include "at32f415_wk_config.h"
#include "at32f415_board.h"
#include "mo_config.h"
#include "mo_heap.h"
#include "mo_msg.h"
#include "usr_i2c.h"
#include "ina3221.h"
#include "usr_main_app.h"
#include "lcd_init.h"
#include "lcd.h"
#include "usr_desplay_task.h"
#include "usr_input_task.h"

/**
  * @brief main function.
  * @param  none
  * @retval none
  */
int main(void) {
    float t=0;
    /* add user code begin 1 */

    /* add user code end 1 */

    /* system clock config. */
    wk_system_clock_config();

    /* config periph clock. */
    wk_periph_clock_config();
    SysTick_Config(SystemCoreClock / 1000);
    /* init debug function. */
    wk_debug_config();

    /* nvic config. */
    wk_nvic_config();

    /* init dma1 channel1 */
    wk_dma1_channel1_init(FALSE);
    /* config dma channel transfer parameter */
    /* user need to modify parameters memory_base_addr and buffer_size */
    wk_dma_channel_config(DMA1_CHANNEL1, (uint32_t)&SPI1->dt, 0, 0);
    dma_channel_enable(DMA1_CHANNEL1, TRUE);

    /* init usart2 function. */
    wk_usart2_init();
    wk_usart2_init();

    /* init spi1 function. */
    wk_spi1_init(SPI_FRAME_8BIT);

    /* init i2c1 function. */
    usr_i2c_init();

    /* init gpio function. */
    wk_gpio_config();
    wk_exint_config();

    /* add user code begin 2 */
    gpio_bits_reset(GPIOA, GPIO_PINS_10 | GPIO_PINS_8 | GPIO_PINS_9);
    /***************MOS START******************/
#if MO_DEBUG_EN
    uart_print_init(1000000);
#endif
    MO_LOG("enter main\r\n");

    mo_msg_init();
    /*Tasks init start here*/
    usr_main_app_task_init();
    usr_display_task_init();
    usr_input_task_init(get_usr_main_task());
    /*Tasks init end here*/
    mo_msg_loop(NULL);
    /******************************/
    /* add user code end 2 */

    return 0;
}
