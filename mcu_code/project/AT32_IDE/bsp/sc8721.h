/**************************************************************************
 * @file sc8721.h
 * @author BryanHe(贺璧) (532352406@qq.com)
 * @brief 
 * @version 0.1
 * @date 2024-02-02
 * 
 * @copyright Copyright (c) 2024
 * 
 *************************************************************************/
#ifndef SC8721__H_H
#define SC8721__H_H
#include<stdint.h>
#include<stdio.h>


#ifdef __cplusplus
extern "C"{
#endif
#include "mo_config.h"
#include "usr_i2c.h"

#define SC8721_IIC_DEV_ADD 0xc4

#define CSO_SET_REG 0x01
#define SLOPE_COMP_REG 0X02 //SLOPE_COMP is used to set VOUT cable drop compensation
#define VOUT_SET_MSB_REG 0X03 //The highest 8-bit of the VOUT_ SET.
#define VOUT_SET_REG 0X04
#define GLOBAL_CTRL_REG 0X05 
#define SYS_SET_REG 0X06

#define RCSO  39 //62kohm
#define _RS_  10 //10mohm

#define FB_DIR_BIT  0X04
#define FB_SEL_BIT 0X10
#define FB_ON_BIT   0X08
#define CFG_LOAD_BIT 0X02
#define DIS_DCDC_EN  0X04

#define BASE_VOLTAGE  5000ul /*5.0V*/


int sc8721_out_vol_cfg(uint16_t out_vol/*mV*/);
int sc8721_current_limit_cfg(int32_t limit_current/*mA*/);
i2c_status_type get_sc8721_status(u8 reg, u8 *dat_buf);
i2c_status_type get_sc8721_init(void);

#ifdef __cplusplus
}
#endif

#endif //SC8721__H_H


