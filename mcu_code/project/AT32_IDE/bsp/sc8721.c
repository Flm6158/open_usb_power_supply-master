/**************************************************************************
 * @file sc8721.c
 * @author BryanHe(贺璧) (532352406@qq.com)
 * @brief 
 * @version 0.1
 * @date 2024-02-02
 * 
 * @copyright Copyright (c) 2024
 * 
 *************************************************************************/
#include "sc8721.h"

u8 sc8721_regs[10];

/**************************************************************************
 * @brief CSO_SET used to set VOUT current reference limit 
    The output current limit is calculated as:
    IOUT_ILIM = ((CSO_SET+1)*4mV*2kΩ)/(Rs*RCSO)

    CSO_SET is reference voltage, set by Reg 0x01<7:0>;
    Rcso = Resistors at CSO pin;
    RS = Current sense resistor value to sense output current;

 * @param limit_current uint in mA
 * @return int 
 *************************************************************************/
int sc8721_current_limit_cfg(int32_t limit_current/*mA*/){
    // IOUT_ILIM
    //CSO_SET = IOUT_ILIM*Rs*RCSO/(4mV*2kΩ)-1
    u8 cso_set;
    int ret=0;
    uint8_t tmp[32];
    i2c_status_type i2c_status;

    cso_set = ((limit_current*_RS_*RCSO)/8)/1000-1;

    tmp[0] = CSO_SET_REG;
    tmp[1] = cso_set;
    i2c_status = usr_i2c_master_transmit(SC8721_IIC_DEV_ADD, tmp, 2, 1000);

    if (i2c_status != I2C_OK) {
        ret=-1;
        MO_LOG("write error:%d,ch_reg:0x%x\r\n", i2c_status, tmp[0]);
    } else {
        // MO_LOG("curr limit:%x\r\n",cso_set);
    }

    tmp[0] = GLOBAL_CTRL_REG;
    tmp[1] = (sc8721_regs[VOUT_SET_MSB_REG-1+2]&0xFB)|(CFG_LOAD_BIT);
    i2c_status = usr_i2c_master_transmit(SC8721_IIC_DEV_ADD, tmp, 2, 1000);
    if (i2c_status != I2C_OK) {
        ret=-1;
    } else {
        // MO_LOG("curr limit:%x\r\n",cso_set);
    }
    
    return ret;
}


/**************************************************************************
 * @brief The VOUT_SET is calculated as:
        VOUT_SET = VOUT_SET_MSB x4+VOUT_SET_LSB) x 20mV
        When FB_SEL signal is 1, the out voltage can be 
        programmed internally via IIC. VOUT offset voltage is 
        decided by 10-bit register (Reg03<7:0> and Reg04<1:0>), a
        20mV/step resolution is given.
        OFFSET= [Reg03<7:0> x 4 + Reg04<1:0>] x 20mV
        FB_ON is the mask control bit of VOUT_REF register. Only 
        when FB_ON=1, the VOUT_REF register value is valid, the 
        VOUT voltage is 5V default. FB_DIR is the direction control 
        bit.
        If FB_DIR=0, the VOUT voltage is:
        VOUT = 5V + OFFSET
        If FB_DIR=1, the VOUT voltage is:
        VOUT = 5V - OFFSET
 * 
 * @param out_vol  uint in mV
 * @return int 
 *************************************************************************/
int sc8721_out_vol_cfg(uint16_t out_vol/*mV*/){
    uint16_t offset_vol;
    u8 vout_set=0,vout_set_msb=0;
    int ret=0;
    uint8_t tmp[32];
    i2c_status_type i2c_status;

    if(out_vol > BASE_VOLTAGE){/* >5.0V */
        offset_vol = out_vol-BASE_VOLTAGE;
        vout_set&=~FB_DIR_BIT;
    }else{ /* <5.0V */
        offset_vol = BASE_VOLTAGE-out_vol;
        vout_set|=FB_DIR_BIT;
    }

    offset_vol /=20;

    vout_set |=FB_SEL_BIT|FB_ON_BIT|(offset_vol&0x0003/*VOUT_SET_LSB*/);
    vout_set_msb = (offset_vol>>2)&0xff;


#if 0
    tmp[0] = VOUT_SET_MSB_REG;
    sc8721_regs[VOUT_SET_MSB_REG-1]=vout_set_msb;
    tmp[1] = sc8721_regs[VOUT_SET_MSB_REG-1];
    i2c_status = usr_i2c_master_transmit(SC8721_IIC_DEV_ADD, tmp, 2, 1000);

    tmp[0] = GLOBAL_CTRL_REG;
    tmp[1] = (sc8721_regs[GLOBAL_CTRL_REG-1]&0xFB)|(CFG_LOAD_BIT);
    i2c_status = usr_i2c_master_transmit(SC8721_IIC_DEV_ADD, tmp, 2, 1000);

    tmp[0] = VOUT_SET_REG;
    tmp[1] = (sc8721_regs[VOUT_SET_REG-1]&0xe0)|vout_set;
    i2c_status = usr_i2c_master_transmit(SC8721_IIC_DEV_ADD, tmp, 2, 1000);
#endif 

#if 1
    tmp[0] = VOUT_SET_MSB_REG;
    sc8721_regs[VOUT_SET_MSB_REG-1]=vout_set_msb;
    tmp[1] = sc8721_regs[VOUT_SET_MSB_REG-1];
    tmp[2] = (sc8721_regs[VOUT_SET_MSB_REG-1+1]&0xe0)|vout_set;
    tmp[3] = (sc8721_regs[VOUT_SET_MSB_REG-1+2]&0xFB)|(CFG_LOAD_BIT);
   // tmp[4] = (sc8721_regs[VOUT_SET_MSB_REG-1+3])|0X80;
    // MO_LOG(" VOL MSB:0x%x,LSB:0x%x\r\n", vout_set_msb, vout_set);

    i2c_status = usr_i2c_master_transmit(SC8721_IIC_DEV_ADD, tmp, 4, 1000);
    if (i2c_status != I2C_OK) {
        ret=-1;
        MO_LOG("write error:%d,ch_reg:0x%x\r\n", i2c_status, tmp[0]);
    } else {
    }
#endif

    // tmp[0] = GLOBAL_CTRL_REG;
    // tmp[1] = CFG_LOAD_BIT;
    // i2c_status = usr_i2c_master_transmit(SC8721_IIC_DEV_ADD, tmp, 2, 1000);
    // if (i2c_status != I2C_OK) {
    //     ret=-1;
    //     MO_LOG("write error:%d,ch_reg:0x%x\r\n", i2c_status, tmp[0]);
    // } else {
    // }

    return ret;
}

i2c_status_type get_sc8721_status(u8 reg, u8 *dat_buf){

    uint8_t tmp[6];
    i2c_status_type i2c_status;

    if(dat_buf == NULL)return I2C_ERR_STEP_1;

    tmp[0] = reg;
    i2c_status = usr_i2c_master_transmit(SC8721_IIC_DEV_ADD, tmp, 1, 1000);

    if (i2c_status == I2C_OK) {
    } else {
        MO_LOG("sc8721 write error:%d,ch_reg:0x%x\r\n", i2c_status, tmp[0]);
        return i2c_status;
    }

    i2c_status = usr_i2c_master_receive(SC8721_IIC_DEV_ADD, dat_buf, 2,1000);
    if (i2c_status != I2C_OK) {
        MO_LOG("sc8721 read error:%d,ch_reg:0x%x\r\n", i2c_status, tmp[0]);
        return i2c_status;
    }

    // MO_LOG("sc8721 s1:%x s2: %x\r\n", dat_buf[0], dat_buf[1]);
    return i2c_status;
}

i2c_status_type get_sc8721_init(void){
    uint8_t tmp[6];
    i2c_status_type i2c_status;

    tmp[0] = 0x01;
    i2c_status = usr_i2c_master_transmit(SC8721_IIC_DEV_ADD, tmp, 1, 1000);

    if (i2c_status == I2C_OK) {
    } else {
        MO_LOG("sc8721 write error:%d,ch_reg:0x%x\r\n", i2c_status, tmp[0]);
        return i2c_status;
    }

    i2c_status = usr_i2c_master_receive(SC8721_IIC_DEV_ADD, sc8721_regs, 8,1000);
    if (i2c_status != I2C_OK) {
        MO_LOG("sc8721 read error:%d,ch_reg:0x%x\r\n", i2c_status, tmp[0]);
        return i2c_status;
    }

    MO_LOG("reg 1:0x%x 2:0x%x 3:0x%x 4:0x%x 5:0x%x 6:0x%x 7:0x%x 8:0x%x\r\n", \
    sc8721_regs[0], sc8721_regs[1],sc8721_regs[2], sc8721_regs[3],sc8721_regs[4], sc8721_regs[5],sc8721_regs[6], sc8721_regs[7]);



    tmp[0] = CSO_SET_REG;
    sc8721_regs[0] = 240;
    tmp[1] = 240;
    i2c_status = usr_i2c_master_transmit(SC8721_IIC_DEV_ADD, tmp, 2, 1000);
    if (i2c_status != I2C_OK) {
        MO_LOG("write error:%d,ch_reg:0x%x\r\n", i2c_status, tmp[0]);
    } else {
    }
     
     tmp[0] = SYS_SET_REG;
    sc8721_regs[SYS_SET_REG-1] &= ~0X08;
    tmp[1] = sc8721_regs[SYS_SET_REG-1];
    i2c_status = usr_i2c_master_transmit(SC8721_IIC_DEV_ADD, tmp, 2, 1000);
    if (i2c_status != I2C_OK) {
        MO_LOG("write error:%d,ch_reg:0x%x\r\n", i2c_status, tmp[0]);
    } else {
    }

    return i2c_status;

}


