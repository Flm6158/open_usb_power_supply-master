/**************************************************************************
 * @file usr_display_task.c
 * @author BryanHe(贺璧) (532352406@qq.com)
 * @brief 
 * @version 0.1
 * @date 2024-02-21
 * 
 * @copyright Copyright (c) 2024
 * 
 *************************************************************************/
#include "usr_main_app.h"
#include "con_bmp.h"
#include "usr_desplay_task.h"

typedef struct usr_dis_tsk {
    mo_task_data tsk;
    mo_u8 cfg_ui_blink;
    OutVolCurrT vc[INPUT_DAT_MAX];
    mo_u16 cycle_buf_end;
    mo_u16 cycle_buf_start;
    VolScaleInforT vscale_infor;
    CurScaleInforT cscale_infor;
    mo_u32 v_y_position;
    mo_u32 monitor_table_en;
    mo_u8 measure_en;
    mo_u8 dis_mini_program_icon;
} UsrDisTskT;

static UsrDisTskT dis_tsk;
static void out_state_ui_handle(OUT_CTRL_T ctrl);
static void draw_monitor_fixed_ui(void);
static void display_draw_main_ui(void);
static void draw_monitor_run_table_ui(mo_u32 v,mo_u32 c);

const mo_task get_usr_display_task(void){
    return &dis_tsk.tsk;
}

const VolScaleInforT v_scale_table[]={
{
    .vol_dis_scale=10, /*Unit is mV*/
    .p_Vunit_str="mV",
},
{
    .vol_dis_scale=50, /*Unit is mV*/
    .p_Vunit_str="mV",
},
{
    .vol_dis_scale=100, /*Unit is mV*/
    .p_Vunit_str="mV",
},
{
    .vol_dis_scale=150, /*Unit is mV*/
    .p_Vunit_str="mV",
},
{
    .vol_dis_scale=200, /*Unit is mV*/
    .p_Vunit_str="mV",
},
{
    .vol_dis_scale=250, /*Unit is mV*/
    .p_Vunit_str="mV",
},
{
    .vol_dis_scale=300, /*Unit is mV*/
    .p_Vunit_str="mV",
},
};

const CurScaleInforT c_scale_table[]={
{    .curr_dis_scale=4,/*Unit is uA*/
    .p_Cunit_str="uA",
    .curr_actual_scale = 4,
},
{    .curr_dis_scale=10,/*Unit is uA*/
    .p_Cunit_str="uA",
    .curr_actual_scale = 10,
},
{    .curr_dis_scale=50,/*Unit is uA*/
    .p_Cunit_str="uA",
    .curr_actual_scale = 50,
},
{    .curr_dis_scale=1,/*Unit is uA*/
    .p_Cunit_str="mA",
    .curr_actual_scale = 1000,
},
{    .curr_dis_scale=5,/*Unit is uA*/
    .p_Cunit_str="mA",
    .curr_actual_scale = 5000,
},
{    .curr_dis_scale=10,/*Unit is uA*/
    .p_Cunit_str="mA",
    .curr_actual_scale = 10000,
},
{    .curr_dis_scale=20,/*Unit is uA*/
    .p_Cunit_str="mA",
    .curr_actual_scale = 20000,
},
{    .curr_dis_scale=40,/*Unit is uA*/
    .p_Cunit_str="mA",
    .curr_actual_scale = 40000,
},
{    .curr_dis_scale=60,/*Unit is uA*/
    .p_Cunit_str="mA",
    .curr_actual_scale = 60000,
},
{    .curr_dis_scale=80,/*Unit is uA*/
    .p_Cunit_str="mA",
    .curr_actual_scale = 80000,
},
};


static void monitor_vol_curr_input(mo_u32 vol,mo_u32 curr){
        
        dis_tsk.vc[dis_tsk.cycle_buf_end].out_vol = vol;
        dis_tsk.vc[dis_tsk.cycle_buf_end].out_curr = curr;
        dis_tsk.cycle_buf_end++;
        dis_tsk.cycle_buf_end %= INPUT_DAT_MAX;

        if(dis_tsk.cycle_buf_end == dis_tsk.cycle_buf_start){
            dis_tsk.cycle_buf_start++;
            dis_tsk.cycle_buf_start %= INPUT_DAT_MAX;
        }
}

static mo_u32 get_max_curr_by_input_buf(void){
    mo_u32 dat_index;
    mo_u32 curr,max_curr=0;
    mo_u32 i=0;

    dat_index=dis_tsk.cycle_buf_start;

     while (dat_index != dis_tsk.cycle_buf_end){

        curr = dis_tsk.vc[dat_index].out_curr;
        if(curr > max_curr) max_curr = curr;
        i++;
        dat_index = (dis_tsk.cycle_buf_start+i)%INPUT_DAT_MAX;
    }

    return max_curr;
}

static mo_u32 get_max_voltage_by_input_buf(void){
    mo_u32 dat_index;
    mo_u32 curr,max=0;
    mo_u32 i=0;

    dat_index=dis_tsk.cycle_buf_start;

     while (dat_index != dis_tsk.cycle_buf_end){

        curr = dis_tsk.vc[dat_index].out_vol;
        if(curr > max) max = curr;
        i++;
        dat_index = (dis_tsk.cycle_buf_start+i)%INPUT_DAT_MAX;
    }

    return max;
}

static void covert_to_str(char *p_str_des,mo_u32 t_dat,mo_u32 t_dat2,u8 str_len){
    mo_u32 i;

    if(t_dat2<10){
        sprintf(p_str_des,"%d.00%d",t_dat,t_dat2);
    }else if(t_dat2<100){
        sprintf(p_str_des,"%d.0%d",t_dat,t_dat2);
    }else{
       sprintf(p_str_des,"%d.%d",t_dat,t_dat2); 
    }
    
    for(i=0; i<str_len; i++){
        if(p_str_des[i]=='\0'){
            p_str_des[i] = '0';
        }
    }

    p_str_des[i]='\0';

}
static void vol_dat_to_string(u8 str_len,char *p_str_des,mo_u32 int_dat/*mV*/){
    
    mo_u32 t_dat,t_dat2;

    if(p_str_des==NULL)return;

    t_dat = int_dat/1000;
    t_dat2 = int_dat%1000;
    covert_to_str(p_str_des,t_dat,t_dat2,str_len);
}
/**************************************************************************
 * @brief 
 * 
 * @param str_len 
 * @param p_str_des 
 * @param curr_dat  in uA
 * @return char* return the display unit string
 *************************************************************************/
static char *curr_dat_to_string(u8 str_len,char *p_str_des,mo_u32 curr_dat){
    mo_u32 i;
    char *curr_uint=0;
    mo_u32 t_dat,t_dat2;

    if(p_str_des==NULL)return "\0";

    t_dat = curr_dat/1000;

    if(t_dat > 999){
        curr_uint = CURR_A;
        t_dat2 = t_dat%1000;
        t_dat = t_dat/1000;
       // sprintf(p_str_des,"%d.%d",t_dat,t_dat2);
       covert_to_str(p_str_des,t_dat,t_dat2,str_len);
    }else if(t_dat){
        curr_uint = CURR_mA;
        t_dat2 = curr_dat%1000;
       // sprintf(p_str_des,"%d.%d",t_dat,t_dat2);
       covert_to_str(p_str_des,t_dat,t_dat2,str_len);
    }else{
        curr_uint = CURR_uA;
        sprintf(p_str_des,"%d",curr_dat);
        for(i=0; i<str_len; i++){
            if(p_str_des[i]=='\0'){
                p_str_des[i] = '0';
            }
        }
    }

    return curr_uint;
}
static char *power_to_string(u8 str_len,char *p_str_des,mo_u32 v,mo_u32 c){
    mo_u32 i;
    char *pw_uint=0;
    mo_u32 pw;
    mo_u32 t_dat,t_dat2;

    pw = (v/10)*(c/100); /*unit uW*/

    if(p_str_des==NULL)return "\0";

    t_dat = pw/1000;

    if(t_dat > 999){
        pw_uint = POWER_W;
        t_dat2 = t_dat%1000;
        t_dat = t_dat/1000;
       // sprintf(p_str_des,"%d.%d",t_dat,t_dat2);
       covert_to_str(p_str_des,t_dat,t_dat2,str_len);
    }else if(t_dat){
        pw_uint = POWER_mW;
        t_dat2 = pw%1000;
       // sprintf(p_str_des,"%d.%d",t_dat,t_dat2);
       covert_to_str(p_str_des,t_dat,t_dat2,str_len);
    }else{
        pw_uint = POWER_uW;
        sprintf(p_str_des,"%d",pw);
        for(i=0; i<str_len; i++){
            if(p_str_des[i]=='\0'){
                p_str_des[i] = '0';
            }
        }
    }

    return pw_uint;
}


static void display_measure_vol_handle(MonitorDatsT dats){
    char tmp[32]={0};
    char send_to_buf[128];
    mo_u32 pw;
    char *curr_uint;
    #define FONT_WIDTH  32
    #define FONT_HEIGH  64
    #define START_POSITION_X 40
    #define START_POSITION_Y  130
    
    /******input monitor ui*/
    memset(tmp,0,sizeof(tmp));
    memset(send_to_buf,0,sizeof(send_to_buf));

    vol_dat_to_string(5,tmp,dats.measured_in_vl);
    LCD_ShowString(START_POSITION_X,START_POSITION_Y,tmp,M_VOLTAGE_COLOR,DIS_BACKGROUND,FONT_HEIGH,0);
    LCD_ShowString(FONT_WIDTH*5+START_POSITION_X,START_POSITION_Y,"V",IN_VOL_COLOR,DIS_BACKGROUND,64,0);
    sprintf(send_to_buf, "m_vol=%s@V,",tmp);

    printf("%s",send_to_buf);

}

static void display_monitor_dat_handle(MonitorDatsT dats){
    char tmp[32]={0};
    char send_to_buf[128];
    mo_u32 pw;
    char *curr_uint;
    
    /******input monitor ui*/
    memset(tmp,0,sizeof(tmp));
    memset(send_to_buf,0,sizeof(send_to_buf));

    vol_dat_to_string(5,tmp,dats.in_vol);
    LCD_ShowString(10,55,tmp,RUN_NUM_COLOR,DIS_BACKGROUND,24,0);
    LCD_ShowString(75,55,"V",IN_VOL_COLOR,DIS_BACKGROUND,24,0);
    sprintf(send_to_buf, "i_vol=%s@V,",tmp);
    

    memset(tmp,0,sizeof(tmp));
    curr_uint=curr_dat_to_string(5,tmp,dats.in_curr);
    LCD_ShowString(10,82,tmp,RUN_NUM_COLOR,DIS_BACKGROUND,24,0);
    LCD_ShowString(75,82,curr_uint,IN_CURR_COLOR,DIS_BACKGROUND,24,0);
    strcat(send_to_buf, "i_cur=");
    strcat(send_to_buf, tmp);
    strcat(send_to_buf, "@");
    strcat(send_to_buf, curr_uint);
    /************************/

   /*******out monitor ui*/
    memset(tmp,0,sizeof(tmp));
    vol_dat_to_string(5,tmp,dats.out_vol);
    LCD_ShowString(120,45,tmp,RUN_NUM_COLOR,DIS_BACKGROUND,24,0);
    LCD_ShowString(180,45,"V",OUT_VOL_COLOR,DIS_BACKGROUND,24,0);
    strcat(send_to_buf, ",o_vol=");
    strcat(send_to_buf, tmp);
    strcat(send_to_buf, "@V,");
   // pw = (dats.out_curr/1000*dats.out_vol);
    memset(tmp,0,sizeof(tmp));
    curr_uint = power_to_string(5,tmp,dats.out_vol,dats.out_curr);
    LCD_ShowString(204,45,tmp,RUN_NUM_COLOR,DIS_BACKGROUND,24,0);
    LCD_ShowString(264,45,curr_uint,OUT_PW_COLOR,DIS_BACKGROUND,24,0);
    //o_pw=500@mW
    strcat(send_to_buf, "o_pw=");
    strcat(send_to_buf, tmp);
    strcat(send_to_buf, "@");
    strcat(send_to_buf, curr_uint);

    memset(tmp,0,sizeof(tmp));
    curr_uint=curr_dat_to_string(5,tmp,dats.out_curr);
    LCD_ShowString(135,73,tmp,RUN_NUM_COLOR,DIS_BACKGROUND,32,0);
    LCD_ShowString(215,73,curr_uint,OUT_CURR_COLOR,DIS_BACKGROUND,32,0);
    strcat(send_to_buf, ",o_cur=");
    strcat(send_to_buf, tmp);
    strcat(send_to_buf, "@");
    strcat(send_to_buf, curr_uint);
    strcat(send_to_buf, "\n");

    printf("%s",send_to_buf);
/*************************/

}

static void display_cfg_dat_handle(CfigDatsT dats){
    char tmp[32]={0};

    char *curr_uint;
    memset(tmp,0,sizeof(tmp));
    vol_dat_to_string(5,tmp,dats.out_vol);
    LCD_ShowString(142,5,tmp,RUN_NUM_COLOR,DIS_BACKGROUND,24,0);
    LCD_ShowString(202,5,"V",CFG_VOL_COLOR,DIS_BACKGROUND,24,0);

    memset(tmp,0,sizeof(tmp));
    curr_uint=curr_dat_to_string(5,tmp,dats.limit_curr*1000);
    LCD_ShowString(220,5,tmp,RUN_NUM_COLOR,DIS_BACKGROUND,24,0);
    LCD_ShowString(280,5,curr_uint,CFG_CURR_COLOR,DIS_BACKGROUND,24,0);
}

static void cfg_dat_send_to_host_handle(CfigDatsT dats){
    char tmp[32]={0};

    char *curr_uint;
    memset(tmp,0,sizeof(tmp));
    vol_dat_to_string(5,tmp,dats.out_vol);
    printf("o_cfg=%s@V\n",tmp);
}

static void display_pd_req_cfg_ui(u8 vol){
    LCD_ShowIntNum(24,(38),vol,2,RUN_NUM_COLOR,DIS_BACKGROUND,12);
    LCD_ShowString((24+12),(38),"V",IN_VOL_COLOR,DIS_BACKGROUND,12,0);
}

static void cfg_pd_req_send_to_host(u8 vol){
    printf("i_cfg=%d@V\n",vol);
}

static void out_pw_ctrl_send_to_host(u8 en){
    printf("o_ctr=%d@V\n",en);
}

void to_sync_all_cfg_to_app(mo_u8 in_req_vol, mo_u8 octl, mo_u32 out_cfg){
    char tmp[32]={0};

    char *curr_uint;
    memset(tmp,0,sizeof(tmp));
    vol_dat_to_string(5,tmp,out_cfg);

    printf("o_cfg=%s@V,o_ctr=%d@V,i_cfg=%d@V\n",tmp,octl,in_req_vol);

    if (dis_tsk.dis_mini_program_icon) {
        dis_tsk.dis_mini_program_icon = 0;
        LCD_Fill(0, 0, LCD_W, LCD_H, DIS_BACKGROUND);
        display_draw_main_ui();
        draw_monitor_run_table_ui(0, 0);
        draw_monitor_fixed_ui();
    } 

}
static void display_draw_main_ui(void){
    CfigDatsT cfg_dat={.out_vol=2700,.limit_curr=3000};
/*********USB IN PUT*****************/
    LCD_ShowString(5,1,"USB-PS",USB_PS_COLOR,DIS_BACKGROUND,32,0);
    LCD_ShowString(0,38,"Req:",GRAY_LABEL_COLOR,DIS_BACKGROUND,12,0);
    display_pd_req_cfg_ui(9);
    // LCD_ShowIntNum(24,(38),9,2,IN_VOL_COLOR,DIS_BACKGROUND,12);
    // LCD_ShowString(24+12,(38+),"V",IN_VOL_COLOR,DIS_BACKGROUND,12,0);
    
    LCD_ShowString(10,55,"5.000",RUN_NUM_COLOR,DIS_BACKGROUND,24,0);
    LCD_ShowString(75,55,"V",IN_VOL_COLOR,DIS_BACKGROUND,24,0);
    LCD_ShowString(10,82,"5.000",RUN_NUM_COLOR,DIS_BACKGROUND,24,0);
    LCD_ShowString(75,82,"A",IN_CURR_COLOR,DIS_BACKGROUND,24,0);
/************************/

/***********/
    usr_LCD_Fill(106,0,110,113,LINE_COLOR);
    usr_LCD_Fill(0,113,319,113,LINE_COLOR);
    
    //LCD_DrawLine(1,113,1,239,LINE_COLOR);
/***********/

/****************cfg ui**************/
    LCD_ShowString(115,1,"CFG",GRAY_LABEL_COLOR,DIS_BACKGROUND,12,0);
    // LCD_ShowString(142,5,"5.000",RUN_NUM_COLOR,DIS_BACKGROUND,24,0);
    // LCD_ShowString(202,5,"V",CFG_VOL_COLOR,DIS_BACKGROUND,24,0);

    // LCD_ShowString(220,5,"5.000",RUN_NUM_COLOR,DIS_BACKGROUND,24,0);
    // LCD_ShowString(280,5,"mA",CFG_CURR_COLOR,DIS_BACKGROUND,24,0);
    display_cfg_dat_handle(cfg_dat);
    usr_LCD_Fill(110,30,319,30,LINE_COLOR);


/*****************/

/*******out monitor ui*/
    LCD_ShowString(115,32,"OUT",GRAY_LABEL_COLOR,DIS_BACKGROUND,12,0);
    LCD_ShowString(120,45,"5.000",RUN_NUM_COLOR,DIS_BACKGROUND,24,0);
    LCD_ShowString(180,45,"V",OUT_VOL_COLOR,DIS_BACKGROUND,24,0);

    LCD_ShowString(204,45,"5.000",RUN_NUM_COLOR,DIS_BACKGROUND,24,0);
    LCD_ShowString(264,45,"W",OUT_PW_COLOR,DIS_BACKGROUND,24,0);

    LCD_ShowString(135,73,"5.000",RUN_NUM_COLOR,DIS_BACKGROUND,32,0);
    LCD_ShowString(215,73,"A",OUT_CURR_COLOR,DIS_BACKGROUND,32,0);
    /*************************/

    // LCD_Fill(OUT_CTRL_BLOCK_POSSITION_X,OUT_CTRL_BLOCK_POSSITION_Y,OUT_CTRL_B_X_END,OUT_CTRL_B_Y_END,USB_PS_OUT_DISABLE_COLOR);
    out_state_ui_handle(OUT_CTRL_DISABLE);
}


static void display_draw_a_table(PointT start_point,TableInforT table_inf){
    mo_u32 i,x_s,y_s,tabl_draw_end;

    //LCD_DrawLine(0,113,319,113,LINE_COLOR);
    tabl_draw_end = table_inf.row_distance*table_inf.row_num+start_point.y;
    for(i=0; i<(table_inf.column_num+1); i++){
        x_s = start_point.x+i*table_inf.column_distance;
        usr_LCD_Fill(x_s,start_point.y,x_s,tabl_draw_end,LINE_COLOR);
    }

    tabl_draw_end = table_inf.column_distance*table_inf.column_num+start_point.x;
    for(i=0; i<(table_inf.row_num+1); i++){
        y_s = start_point.y+i*table_inf.row_distance;
        usr_LCD_Fill(start_point.x,y_s,tabl_draw_end,y_s,LINE_COLOR);
    }

}
static void update_scale_ui_infor(VolScaleInforT vscale_infor,CurScaleInforT cscale_infor){
   
    mo_u32 str_start_x;
    str_start_x = TABLE_START_X+(COLUMN_DES*COLUMN_NUM)+3;

    LCD_ShowIntNum(str_start_x+24,160,vscale_infor.vol_dis_scale,4,RUN_NUM_COLOR,DIS_BACKGROUND,12);
    LCD_ShowString(str_start_x+24+24,160,vscale_infor.p_Vunit_str,OUT_VOL_COLOR,DIS_BACKGROUND,12,0);

    LCD_ShowIntNum(str_start_x+24,180,cscale_infor.curr_dis_scale,4,RUN_NUM_COLOR,DIS_BACKGROUND,12);
    LCD_ShowString(str_start_x+24+24,180,cscale_infor.p_Cunit_str,OUT_CURR_COLOR,DIS_BACKGROUND,12,0);

}
static void draw_monitor_fixed_ui(void){
    mo_u32 i;
    mo_u32 str_start_y,str_start_x;

    str_start_y = TABLE_START_Y+(ROW_DISTANCE*ROW_NUMBER)+3;
    for(i=0; i<COLUMN_NUM; i++){
        if(!(i%2)){
            LCD_ShowIntNum(TABLE_START_X+i*COLUMN_DES,str_start_y,i,(1+i/10),GRAY_LABEL_COLOR,DIS_BACKGROUND,12);
        }  
    }
    LCD_ShowIntNum(TABLE_START_X+i*COLUMN_DES-12,str_start_y,i,(1+i/10),GRAY_LABEL_COLOR,DIS_BACKGROUND,12);
   // LCD_ShowString(start_point.x+(i-2)*table_inf.column_distance+12,str_start_y,"S",GRAY_LABEL_COLOR,DIS_BACKGROUND,12,0);

    str_start_x = TABLE_START_X+(COLUMN_DES*COLUMN_NUM)+3;
    str_start_y=TABLE_START_Y+ROW_DISTANCE*ROW_NUMBER-5;

    for(i=0; i<ROW_NUMBER+1; i++){
        if(!(i%2))
            LCD_ShowIntNum(str_start_x,str_start_y,i*10,3,GRAY_LABEL_COLOR,DIS_BACKGROUND,12);
        
        str_start_y-=ROW_DISTANCE;
    }
    update_scale_ui_infor(dis_tsk.vscale_infor,dis_tsk.cscale_infor);
}

static VolScaleInforT get_v_scale_infor_by_input_vol(mo_u32 voltage){
    mo_u32 i;
    mo_u32 table_size = sizeof(v_scale_table)/sizeof(VolScaleInforT);
    VolScaleInforT ret_infor = v_scale_table[(table_size-1)];

    for(i=0; i<table_size; i++){
        if((v_scale_table[i].vol_dis_scale*TABLE_HEIGHT) > voltage){
            ret_infor = v_scale_table[i];
            break;
        }
    }

    return ret_infor;
}

static CurScaleInforT get_curr_scale_infor_by_input_curr(mo_u32 current){
    mo_u32 i;
    mo_u32 table_size = sizeof(c_scale_table)/sizeof(CurScaleInforT);
    CurScaleInforT ret_infor = c_scale_table[(table_size-1)];

    for(i=0; i<table_size; i++){
        if((c_scale_table[i].curr_actual_scale*TABLE_HEIGHT) > current){
            ret_infor = c_scale_table[i];
            break;
        }
    }
    
    return ret_infor;
}

static void draw_monitor_run_table_ui(mo_u32 v,mo_u32 c){
    mo_u32 i;
    mo_u32 str_start_y,str_start_x;
    mo_u32 p_des;
    mo_u32 y_end;
    mo_u32 y_deta_start,y_start;
    mo_u32 y_max_point;
    mo_u32 dat_index;
    VolScaleInforT vol_scale;
    CurScaleInforT cur_scale;

    PointT start_point={.x=TABLE_START_X,.y=TABLE_START_Y};
    TableInforT table_inf={.row_distance = ROW_DISTANCE,.row_num=ROW_NUMBER,
                            .column_distance=COLUMN_DES,.column_num=COLUMN_NUM};

    if(dis_tsk.monitor_table_en==0)return;

    monitor_vol_curr_input(v,c);

    vol_scale = get_v_scale_infor_by_input_vol(get_max_voltage_by_input_buf());
    cur_scale = get_curr_scale_infor_by_input_curr(get_max_curr_by_input_buf());

    usr_LCD_Fill(TABLE_START_X,TABLE_START_Y,TABLE_START_X+TABLE_WIDTH,\
                TABLE_START_Y+TABLE_HEIGHT,DIS_BACKGROUND);

    display_draw_a_table(start_point,table_inf);

    if(vol_scale.vol_dis_scale != dis_tsk.vscale_infor.vol_dis_scale ||\
     cur_scale.curr_actual_scale != dis_tsk.cscale_infor.curr_actual_scale){
        dis_tsk.vscale_infor = vol_scale;
        dis_tsk.cscale_infor = cur_scale;
        update_scale_ui_infor(dis_tsk.vscale_infor,dis_tsk.cscale_infor);
    }

    y_start = start_point.y+TABLE_HEIGHT;
    y_max_point = TABLE_HEIGHT;

    i=0;
    dat_index=dis_tsk.cycle_buf_start;

    p_des = dis_tsk.vc[dat_index].out_vol/dis_tsk.vscale_infor.vol_dis_scale;
    if(p_des>y_max_point)p_des=y_max_point;
    y_deta_start = y_start-p_des;

   // MO_LOG("e:%d,s:%d\r\n",dis_tsk.cycle_buf_end,dis_tsk.cycle_buf_start);
    while (dat_index != dis_tsk.cycle_buf_end){

        p_des = dis_tsk.vc[dat_index].out_vol/dis_tsk.vscale_infor.vol_dis_scale;
        if(p_des>y_max_point)p_des=y_max_point;

        y_end = y_start-p_des;
        LCD_DrawLine(start_point.x+i,y_deta_start,start_point.x+i,y_end,OUT_VOL_COLOR);
        y_deta_start = y_end;

        i++;
        dat_index = (dis_tsk.cycle_buf_start+i)%INPUT_DAT_MAX;
    }
    
    //MO_LOG("i:%d e:%d\r\n",i,dis_tsk.cycle_buf_end);

#if 1
    i=0;
    dat_index=dis_tsk.cycle_buf_start;

    p_des = dis_tsk.vc[dat_index].out_curr /dis_tsk.cscale_infor.curr_actual_scale;
    if(p_des>y_max_point)p_des=y_max_point;
    y_deta_start = y_start-p_des;

   // MO_LOG("e:%d,s:%d\r\n",dis_tsk.cycle_buf_end,dis_tsk.cycle_buf_start);
    while (dat_index != dis_tsk.cycle_buf_end){

        p_des = dis_tsk.vc[dat_index].out_curr /dis_tsk.cscale_infor.curr_actual_scale;
        if(p_des>y_max_point)p_des=y_max_point;

        y_end = y_start-p_des;
        LCD_DrawLine(start_point.x+i,y_deta_start,start_point.x+i,y_end,OUT_CURR_COLOR);
        y_deta_start = y_end;

        i++;
        dat_index = (dis_tsk.cycle_buf_start+i)%INPUT_DAT_MAX;
    }
#endif
}

static void out_state_ui_handle(OUT_CTRL_T ctrl){
    #define TXT_OFFSET_X 3
    #define TXT_OFFSET_Y 2
    if(ctrl == OUT_CTRL_DISABLE){
        LCD_Fill(OUT_CTRL_BLOCK_POSSITION_X,OUT_CTRL_BLOCK_POSSITION_Y,OUT_CTRL_B_X_END,OUT_CTRL_B_Y_END,USB_PS_OUT_DISABLE_COLOR);
        LCD_ShowString(OUT_CTRL_BLOCK_POSSITION_X+TXT_OFFSET_X,OUT_CTRL_BLOCK_POSSITION_Y+TXT_OFFSET_Y,"OFF",USB_PS_O_OFF_TXT_COLOR,USB_PS_OUT_DISABLE_COLOR,32,0);
    }else{
        LCD_Fill(OUT_CTRL_BLOCK_POSSITION_X,OUT_CTRL_BLOCK_POSSITION_Y,OUT_CTRL_B_X_END,OUT_CTRL_B_Y_END,USB_PS_OUT_ENABLE_COLOR);
        LCD_ShowString(OUT_CTRL_BLOCK_POSSITION_X+TXT_OFFSET_X+6,OUT_CTRL_BLOCK_POSSITION_Y+TXT_OFFSET_Y,"ON",USB_PS_O_ON_TXT_COLOR,USB_PS_OUT_ENABLE_COLOR,32,0);
    } 
}


static void display_task_handle(mo_task tsk, mo_msg_id msg_id, mo_msg msg) {
    switch (msg_id) {
        case USR_LCD_INIT_START: {
            LCD_Init();//LCD初始化
            LCD_Fill(0,0,LCD_W,LCD_H,DIS_BACKGROUND);

            display_draw_main_ui();
            draw_monitor_run_table_ui(0,0);
            draw_monitor_fixed_ui();

        } break;
        case USR_LCD_UPDATE_MONITOR_DAT:{
            #if 1
            MonitorDatsT *dats = (MonitorDatsT*)msg;

            if (dis_tsk.dis_mini_program_icon) break;

            display_monitor_dat_handle(*dats);
            #if 1
            if(dis_tsk.measure_en){
                display_measure_vol_handle(*dats);
            }else{
                draw_monitor_run_table_ui(dats->out_vol,dats->out_curr);
            }
            #else
            draw_monitor_run_table_ui(dats->out_vol,dats->out_curr);
            #endif 
        #endif
        }
        break;
        case USR_LCD_MEASURE_VOL_TOGGLE:{
            dis_tsk.measure_en = !dis_tsk.measure_en;
            if(dis_tsk.measure_en){
                usr_LCD_Fill(TABLE_START_X,TABLE_START_Y,TABLE_START_X+TABLE_WIDTH,\
                TABLE_START_Y+TABLE_HEIGHT,DIS_BACKGROUND);
            }
        }
            break;

        case USR_LCD_UPDATE_OUT_CFG_DAT:{
            CfigDatsT *dats = (CfigDatsT*)msg;
            display_cfg_dat_handle(*dats);
        }
            break;

        case USR_LCD_CFG_UI_ACTIVE:
            //mo_msg_cancel_all(tsk,USR_LCD_CFG_UI_ACTIVE_UPDATE);
            mo_msg_send(tsk,USR_LCD_CFG_UI_ACTIVE_UPDATE,0,0);
            break;
        case USR_LCD_CFG_UI_INACTIVE:
            mo_msg_cancel_all(tsk,USR_LCD_CFG_UI_ACTIVE_UPDATE);
            display_cfg_dat_handle(main_app_get_cfg_dat());
            dis_tsk.cfg_ui_blink=1;
            break;
        case USR_LCD_CFG_UI_ACTIVE_UPDATE:

            if(!dis_tsk.cfg_ui_blink){
                dis_tsk.cfg_ui_blink=1;
                display_cfg_dat_handle(main_app_get_cfg_dat());
            }else{
                dis_tsk.cfg_ui_blink=0;
                if(main_app_get_cfg_mode() == VOL_CFG_M){
                    LCD_ShowString(142,5,"     ",RUN_NUM_COLOR,DIS_BACKGROUND,24,0);
                }else if(main_app_get_cfg_mode() == CURR_CFG_M){
                    LCD_ShowString(220,5,"     ",RUN_NUM_COLOR,DIS_BACKGROUND,24,0);
                }
            }
            mo_msg_cancel_all(tsk,USR_LCD_CFG_UI_ACTIVE_UPDATE);
            mo_msg_send(tsk,USR_LCD_CFG_UI_ACTIVE_UPDATE,0,400);
            break;
        case USR_LCD_TEST_MSG:
            if(dis_tsk.monitor_table_en)dis_tsk.monitor_table_en=0;
            else dis_tsk.monitor_table_en=1;
            break;
        case USR_LCD_PD_REQ_UI_UPDATE:
            display_pd_req_cfg_ui(*(mo_u8*)msg);
            break;
        case USR_SYNC_PD_REQ_VOL_TO_HOST:
            cfg_pd_req_send_to_host(*(mo_u8*)msg);
            break;
        case USR_SYNC_OVOL_TO_HOST:{
            CfigDatsT *dats = (CfigDatsT*)msg;
            cfg_dat_send_to_host_handle(*dats);
        }
            break;
        case USR_HOST_CONNECTED_TO_SYNC_DATS:
            break;
        case USR_LCD_POWER_OUT_UI_UPDATE:{
            OUT_CTRL_T *ctrl = (OUT_CTRL_T*)msg;
            out_state_ui_handle(*ctrl);
            out_pw_ctrl_send_to_host(*ctrl);
        }
            break;
        case USR_LCD_POWER_OUT_UI_UPDATE_BY_APP:{
            OUT_CTRL_T *ctrl = (OUT_CTRL_T*)msg;
            out_state_ui_handle(*ctrl);
        }
            break;
        case USR_LCD_TOGGLE_WEIXIN_MINI_PROGRAM_ICON:
            if (dis_tsk.dis_mini_program_icon) {
                dis_tsk.dis_mini_program_icon = 0;
                LCD_Fill(0, 0, LCD_W, LCD_H, DIS_BACKGROUND);
                display_draw_main_ui();
                draw_monitor_run_table_ui(0, 0);
                draw_monitor_fixed_ui();
            } else {
                dis_tsk.dis_mini_program_icon = 1;
                LCD_Fill(0, 0, LCD_W, LCD_H, WHITE);
                LCD_ShowPicture(40, 1, 237ul, 239ul, con_bmp);
            }

            break;
        default:
            break;

    }
}

void usr_display_task_init(void){

    memset(&dis_tsk,0,sizeof(dis_tsk));
    dis_tsk.tsk.handler = display_task_handle;
    dis_tsk.cfg_ui_blink=1;

    dis_tsk.cscale_infor.curr_actual_scale = 1000;
    dis_tsk.cscale_infor.curr_dis_scale=1;
    dis_tsk.cscale_infor.p_Cunit_str = "mA";
    dis_tsk.vscale_infor.p_Vunit_str = "mV";
    dis_tsk.vscale_infor.vol_dis_scale = 100;
    // dis_tsk.v_y_position = TABLE_START_Y+ROW_DISTANCE*ROW_NUMBER;
     dis_tsk.monitor_table_en = 1;

    dis_tsk.vc[dis_tsk.cycle_buf_end].out_vol = 0;
    dis_tsk.vc[dis_tsk.cycle_buf_end].out_curr = 0;
    dis_tsk.cycle_buf_end++;

    mo_msg_cancel_all(&dis_tsk.tsk,USR_LCD_INIT_START);
    mo_msg_send(&dis_tsk.tsk,USR_LCD_INIT_START,NULL,1000);
    
}


