#include "DSP2833x_Device.h"                    // DSP2833x Headerfile Include File
#include "DSP2833x_Examples.h"                  // DSP2833x Examples Include File
#include "w5300.h"
#include <math.h>
/////////////////////controler progress param////////////////
//1.0 :adc sample value ,3 phase current and voltage//////
volatile float Vac=0.0;
volatile float Ia =0.0;	   // A相电流采集值							
volatile float Ib =0.0;	   // B相电流采集值
volatile float Ic =0.0;     // C相电流采集值
volatile float Idc=0.0;     // 直流电流采集值

volatile float Vdc=0.0;     // 直流电压采集值

volatile float Vdc_low=200.0;//直流电压欠压保护点
volatile float Vdc_high=600.0;//直流电压过压保护垫
volatile float Uac_low=200.0;//交流电压欠压保护点
volatile float Uac_high=245.0;//交流电压过压保护点

volatile float speed_low = 200.0,speed_start=300;


/////////////////////////////////
volatile float VdcStr[4]={0,0,0,0};
volatile float VdcNow=0,delta_vdc;	//   逆变器母线电压
volatile int VdcCount=0,BrakeFlag=0,BrakeTime=0,WaitInverter=0;


/************************************SCI communication*******************/
Uint16 ModbusCRCLo[],ModbusCRCHi[];

/************************************SCI communication*******************/ 

/*-----------------------------------------------------------------------------
	Default initalizer for the CLARKE object.
-----------------------------------------------------------------------------*/                     
#define CLARKE_DEFAULTS { 0.0, \
                          0.0, \
                          0.0, \
                          0.0, \
                          0.0, \
              			} 	
          									
/*-----------------------------------------------------------------------------
Default initalizer for the PARK object.
-----------------------------------------------------------------------------*/                     
#define PARK_DEFAULTS {   0.0, \
                          0.0, \
                          0.0, \
                          0.0, \
                          0.0, \
                          0.0, \
                          0.0,   \
						  2.6,\
					  }

//电流控制PI参数             			                   
#define PIDIQ_DEFAULTS   { 	0,\
/*  Fdb   */            	0,\
/*  Err   */             	0,\
/*  Kp   */	               	2,\
/*  Up   */                 0,\
/*  Ui   */	               	0,\
/*  OutPreSat   */        	0,\
/*  OutMax   */             600,\
/*  OutMin   */        		-600,\
/*  Out   */                0,\
/*  Ki  */                 	0.00005,\
						 }

//直流电压控制PI参数
#define PIDVDC_DEFAULTS   { 0,\
/*  Fdb   */            	0,\
/*  Err   */             	0,\
/*  Kp   */	               	0.005,\
/*  Up   */                 0,\
/*  Ui   */	               	0,\
/*  OutPreSat   */        	0,\
/*  OutMax   */             16,\
/*  OutMin   */        		-5,\
/*  Out   */                0,\
/*  Ki  */                 	0.0005,\
						  }

#define PIDSPEED_DEFAULTS   { 0,\
/*  Fdb   */            	0,\
/*  Err   */             	0,\
/*  Kp   */	               	-0.04,\
/*  Up   */                 0,\
/*  Ui   */	               	0,\
/*  OutPreSat   */        	0,\
/*  OutMax   */             17,\
/*  OutMin   */        		-17,\
/*  Out   */                0,\
/*  Ki  */                 	0.005,\
						  }

#define Dis_Para_DEFAULTS {\
							0,0,0,0,0,0,0,0,0,0,0,0,0,0,\
							0,0,0,0,0,0,0,0,0,0,0,0,0,0,\
							0,0,0,0,0,0,0,0,0,0,0,0,0,0,\
							1199,0.0008333333,0,0,{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,},\
							}

							                    
#define IPARK_DEFAULTS {  0.0, \
                          0.0, \
                          0.0, \
                          0.0, \
                          0.0, \
						  0.0, \
              		   }
#define CURR_DEFAULTS {	0.0015,\
						0.0,  \
						0.0,  \
						0.0,  \
						0.0,  \
						0.0,  \
						0.0,  \
						0.0,  \
						0.0,  \
					   }


#define SVGENDQ_DEFAULTS {	0,\
							0,\
							0,\
							0,\
							0,\
						 }
      

#define TCPIPDATA_DEFAULTS {	0,\
							    0,\
							    0,\
							   {0},\
						 }
#define TCPIPDATA1_DEFAULTS {  0,\
                               0,\
							   0,\
							   0,\
							   0,\
                               0.0,\
                              }
#define TCPIPDATA2_DEFAULTS {  0,\
							   0,\
							   0,\
							   {0.0},\
                            }

#define Uart1_DEFAULTS  {\
/*Tx_Data1*/             {0x08,0x04,0x30,0,0,0,0,0},\
/*Rx_Data1*/             {0,0,0,0,0,0,0,0},\
/*Tx_Data2*/             {0x01,0x00,0,0,0,0,0,0},\
/*Rx_Data2*/             {0,0,0,0,0,0,0,0},\
/*Rx_Disp*/              {0,0,0,0,0,0,0,0},\
/*Tx_Num1*/               8,\
/*Rx_Num1*/               32,\
/*Tx_Num2*/               8,\
/*Rx_Num2*/               8,\
                          NULL,\
/*Tx_Cnt*/                0,\
/*Rx_Cnt*/                0,\
/*Rx_Flag*/               0,\
/*Tx_Flag*/               0,\
                          1,\
                          0,\
                          0,\
                        }
#define Uart2_DEFAULTS  {\
/*Tx_Data1*/             {0x01,0x03,0x08,0,0,0,0,0},\
/*Rx_Data1*/             {0,0,0,0,0,0,0,0},\
/*Tx_Data2*/             {0x01,0x00,0,0,0,0,0,0},\
/*Rx_Data2*/             {0,0,0,0,0,0,0,0},\
/*Rx_Disp*/              {0,0,0,0,0,0,0,0},\
/*Tx_Num1*/               8,\
/*Rx_Num1*/               32,\
/*Tx_Num2*/               8,\
/*Rx_Num2*/               8,\
                          NULL,\
/*Tx_Cnt*/                0,\
/*Rx_Cnt*/                0,\
/*Rx_Flag*/               0,\
/*Tx_Flag*/               0,\
                          1,\
                          0,\
                          0,\
                          0,\
                        }

#define RUNSTS_DEFAULTS {\
                            0,\
                            0,\
                            0,\
                            0x14,\
                            0,\
                            0,\
                            0,\
                            0,\
                            0,\
                            0,\
                            0,\
                            }

#define MOTOR_DATA_DEFAULTS {1000,10000,0,0,0,0,0,0,0}

#define Energy_DEFAULTS    {\
                            0,\
                            0,\
                            0,\
                            0,\
                            0,\
                            0,\
                            0,\
                            0,\
                            0,\
                            0,\
                            0,\
                            0,\
                            0,\
                            0,\
                            0,\
                            0,\
                            3599971200230398157,\
                            -1700000000000000000,\
                            2.7778e-10f,\
                           }

MOTOR_DATA motor_dat       = MOTOR_DATA_DEFAULTS;
RUNSTS  run_sts=RUNSTS_DEFAULTS;
CLARKE         I_clarke    = CLARKE_DEFAULTS;
PARK           V_park      = PARK_DEFAULTS;
PARK           I_park      = PARK_DEFAULTS;
IPARK          I_ipark     = IPARK_DEFAULTS;   
PIDREG         Id_pidreg   = PIDIQ_DEFAULTS;
PIDREG         Iq_pidreg   = PIDIQ_DEFAULTS;   
PIDREG         V_pidreg    = PIDVDC_DEFAULTS;
PIDREG         Speed_pidreg    = PIDSPEED_DEFAULTS;
CURR_ADJ       V_CURR_ADJ  = CURR_DEFAULTS; 

SVGENDQ        svgen       = SVGENDQ_DEFAULTS;	//SVPWM初始化
TCPIPDATA      TcpipdataA   = TCPIPDATA_DEFAULTS;
TCPIPDATA      TcpipdataB   = TCPIPDATA_DEFAULTS;
TCPIPDATA      TcpipdataC   = TCPIPDATA_DEFAULTS;
TCPIPDATA      TcpipdataDC   = TCPIPDATA_DEFAULTS;
TCPIPDATA1     Tcpdataaver  = TCPIPDATA1_DEFAULTS;
TCPIPDATA2     Tcpdatatest  = TCPIPDATA2_DEFAULTS;

Display 		Dis_Para    =Dis_Para_DEFAULTS;
Uart            Uart1       = Uart1_DEFAULTS;
Uart            Uart2       = Uart2_DEFAULTS;

Energy         ENRG_Data    = Energy_DEFAULTS;

char  ReadAd(void);
void  clarke_calc(CLARKE_handle v);
void  park_calc(PARK_handle v);
void  CurrControl(Curr_handle v);
void  ipark_calc(IPARK_handle v);

void  MPPTControl1(void);
void  CtrlProcess (void);
void  pid_reg_calc(PIDREG_handle v);
void  svgendq_calc(SVGENDQ_handle v);
void  fault_action(void);
void  Paramcalc2(void);
void  rotor_pos_calc(void);

void Scic_Check(void);
void Scib_Check(void);
void Scib_Data_Process(void);
void Scib_Data_Tx(void);
void Scic_Data_Process(void);
void Scic_Data_Tx(void);
void RESET_SCIB(void);
void RESET_SCIC(void);
void GetCrcCode(Uint16 len,Uint16 * str);
void int_char(Uint16 len, Uint16 * Dest,Uint16 * Source);

void loopback_tcps(SOCKET s, uint16 port, uint16 mode);
void resetw5300(void);

void InitI2C(void);
void InitI2CGpio();
Uint16 WriteData(Uint16 *Wdata, Uint16 RomAddress, Uint16 number);
Uint16 ReadData(Uint16  *RamAddr, Uint16 RomAddress, Uint16 number);
void I2C_Operation(void);
void WR_Flash(Uint16* x);

void ENRG_Compute(Energy_handle E);

interrupt void EPwm1ISR(void);
void c46_DOL(void);
void Paramcalc(void);

void reset_status(void);

volatile unsigned int speed_rs_count=0;

volatile Uint32 rs_time = 0;

float R25_N=0.1,T25_N=0.003354,T0=273.15,Vt=5.05,B5025_N=0.000253164,Rt=51;//B=3950,T25=298.15,Rt为上端分压电阻
volatile float R1=10;
volatile float Vtemp;

float offset1=120,offset2=120,offset3=120;

volatile int mode_select=0;
volatile int P_set=0;
int P_rated=50;
float vbus_ref=420;
/*******************/

//TCP/IP通讯相关
uint8 data_tcprx[20];  
Uint16 sign1=0,sign2=0,sign3=0;
Uint16 sign4=0,sign5=0,sign6=0;
Uint16 sign7=0,sign8=0;
Uint16 count1=1,count2=1,count3=1;
float * Vaver_tcppoint;
Uint16 TCP_count=0;
uint8   ch1_str[640];
uint8   ch2_str[640];
uint8   ch3_str[640];
uint8   ch4_str[640];
uint8   ch5_str[640];
uint8   ch6_str[640];
uint8   ch7_str[640];
uint8   ch8_str[640];
float  * socket_ch1;//20
float  * socket_ch2;
float  * socket_ch3;
float  * socket_ch4;
float  * socket_ch5;
float  * socket_ch6;
float  * socket_ch7;
float  * socket_ch8;

Uint16 tcp_ok=0;
Uint16 socket_mun=0,count_t=0;

volatile Uint16 data_req=0,data_ready=0;
u16 tst;

volatile int WR_En=0;

void main(void)
{
	int i,Fault_I;
	float temp;
   //w5300 ip mac 
   uint8 tx_mem_conf[8] = {8,8,8,8,8,8,8,8};          // for setting TMSR regsiter
   uint8 rx_mem_conf[8] = {8,8,8,8,8,8,8,8};          // for setting RMSR regsiter
                                  // buffer for loopack data 
   uint8 ip[4] = {192,168,0,15};                      // for setting SIP register
   uint8 gw[4] = {192,168,0,1};                       // for setting GAR register
   uint8 sn[4] = {255,255,255,0};                     // for setting SUBR register
   uint8 mac[6] = {0x00,0x08,0xDC,0x00,111,207};      // for setting SHAR register
	
	InitSysCtrl();
	InitGpio();
	InitEPwm1Gpio();
	InitEPwm2Gpio();
	InitEPwm3Gpio();
	InitTzGpio();
	InitXintf16Gpio();
   	InitEQep1Gpio();
	InitSciGpio();
    InitI2CGpio();
    InitI2C();

    InitAdc();
    
	DINT;
	InitPieCtrl();
	IER = 0x0000;
	IFR = 0x0000;

	InitPieVectTable();

	I2C_Operation();

	EALLOW;       // This is needed to write to EALLOW protected registers
	PieVectTable.EPWM1_INT = &EPwm1ISR;
	EDIS;         // This is needed to disable write to EALLOW protected registers

	resetw5300();
	InitEPwm();   // This function exists in Example_EPwmSetup.c
	InitEQep();
	iinchip_init();
	InitSci();
   /* allocate internal TX/RX Memory of W5300 */
   if(!sysinit(tx_mem_conf,rx_mem_conf))           
   {
      while(1);
   }
  
   setSHAR(mac);                                      // set source hardware address
   
   #ifdef __DEF_IINCHIP_PPP__
      if(pppinit((uint8*)"test01", 6, (uint8*)"pppoe1000", 9)!=1)
      {
         //printf("PPPoE fail.\r\n");
         while(1);
      }
      close(0);
   #else
      /* configure network information */
     setGAR(gw);                                     // set gateway IP address
     setSUBR(sn);                                    // set subnet mask address
     setSIPR(ip);                                    // set source IP address
   #endif
   
   /* verify network information */
    getSHAR(mac);                                      // get source hardware address 
    getGAR(gw);                                        // get gateway IP address      
    getSUBR(sn);                                       // get subnet mask address     
    getSIPR(ip);                                       // get source IP address       
    #define TCP_PORT  8000 
    #define TCP_PORT1 8001
	IER |= M_INT3;

	// Enable TINT0 in the PIE: Group 3 interrupt 1
	PieCtrlRegs.PIEIER3.bit.INTx1 = 1;


	// Enable global Interrupts and higher priority real-time debug events:
	EINT;     // Enable Global interrupt INTM
	ERTM;     // Enable Global realtime interrupt DBGM
  
    c46_DOL();

	Speed_pidreg.Ref=1450;

	V_pidreg.Kp    = 0.1;
	V_pidreg.Ki    = 0.0002;
	V_pidreg.OutMax= 15;
	V_pidreg.OutMin= -3;
	Id_pidreg.Kp    = 15.0;
	Id_pidreg.Ki    = 0.00075;
	Id_pidreg.OutMax= 600.0;
	Id_pidreg.OutMin= -600.0;
	Iq_pidreg.Kp    = 15.0;
	Iq_pidreg.Ki    = 0.00075;
	Iq_pidreg.OutMax= 600.0;
	Iq_pidreg.OutMin= -600.0;	
    socket_ch1 = (float *)ch1_str;
    socket_ch2 = (float *)ch2_str;
    socket_ch3 = (float *)ch3_str;
    socket_ch4 = (float *)ch4_str;
    socket_ch5 = (float *)ch5_str;
    socket_ch6 = (float *)ch6_str;
    socket_ch7 = (float *)ch7_str;
    socket_ch8 = (float *)ch8_str;
    Vaver_tcppoint = (float *)Tcpdataaver.strr;


/************************电流调零**************************/
	i=0;
	while(i<10)
	{
		while(!Dis_Para.status);			
		Dis_Para.status=0;
		i++;
	} 
	Dis_Para.status|=0x04;//调零结束
	 
	temp=Dis_Para.Ia_sum_t * Dis_Para.Count_Ratio; 	
	offset1=offset1+temp;

	temp=Dis_Para.Ic_sum_t * Dis_Para.Count_Ratio; 	
	offset2=offset2+temp;

	temp=Dis_Para.Idc_sum_t * Dis_Para.Count_Ratio;	
	offset3=offset3-temp;

/**************************************************/

		      
	while(1)
	{
		loopback_tcps(0,TCP_PORT,0);
		loopback_tcps(1,TCP_PORT1,0);
       if(tcp_ok==1)
         {
             if(sign1==1)
             {
                 sign1=0;
                 send(1,ch1_str,1280);
             }
             if(sign2==1)
             {
                 sign2=0;
                 send(1,ch2_str,1280);
             }
             if(sign3==1)
             {
                 sign3=0;
                 send(1,ch3_str,1280);
             }
             if(sign4==1)
             {
                 sign4=0;
                 send(1,ch4_str,1280);
             }
             if(sign5==1)
             {
                 sign5=0;
                 send(1,ch5_str,1280);
             }
             if(sign6==1)
             {
                 sign6=0;
                 send(1,ch6_str,1280);
             }
             if(sign7==1)
             {
                 sign7=0;
                 send(1,ch7_str,1280);
             }
             if(sign8==1)
             {
                 sign8=0;
                 send(1,ch8_str,1280);
             }
         }
/************************指示灯控制*****************************/	
		if(run_sts.run_flag)
			RUNLED = 1;
		else
			RUNLED = 0;
		if((run_sts.fault1)&&(!(run_sts.fault1 & 0x02)))
			FAULTLED = 1;
		else
			FAULTLED = 0;

		if(Dis_Para.Tem>50) FAN_ON
		else if(Dis_Para.Tem<47) FAN_OFF 
/************************指示灯控制*****************************/

/************************过压恢复*****************************/
		if((run_sts.fault1 & 0x08)&&(Dis_Para.Udc<(Vdc_high-40)))
		{
			run_sts.fault1 &= 0xfff7;
		} 
/************************过压恢复*****************************/
		delta_vdc = Dis_Para.Udc-vbus_ref;
		if((delta_vdc > 10)||(delta_vdc < -10))
		{
		    if(!run_sts.run_flag)
		    {
		        run_sts.fault1 |=0x04;
		        fault_action();
		    }
		    if((delta_vdc > 80)||(delta_vdc < -80))
		    {
                run_sts.fault1 |=0x04;
                fault_action();
		    }
		}
		else
		    run_sts.fault1 &= 0xfffb;

/************************转速低*****************************/
		if((Dis_Para.Speed < speed_low)&&(!(run_sts.fault1&0x10)))
		{
			run_sts.fault1 |=0x10;
			fault_action();
		}
		if((run_sts.fault1 & 0x10)&&(Dis_Para.Speed > speed_start))
		{
				run_sts.fault1 &=0xffef;	 //清除故障

		}  
/************************转速低*****************************/
			
/************************过流保护及恢复*****************************/
		Fault_I = EPwm1Regs.TZFLG.bit.OST ;	
		if(Fault_I)
		{
			run_sts.fault1 |= 0x20;
			TZCLR();
			fault_action();
		}
		else if(run_sts.fault1&0x20)
		{
			run_sts.fault1 &= 0xffdf;
			c46_DOL();
		}  

/************************过流保护及恢复*****************************/

//矢量模式 ，SCIC通讯超时,关机
        if(Uart2.Time_outs > 100000)
        {
            if((run_sts.run_flag)&&mode_select)
            {
                run_sts.fault1|=0x02;
                fault_action();
            }
        }
/************************无其他故障，等待逆变器启动*****************************/


/************************无其他故障，等待****************************/
	    Paramcalc2();

		Tcpdataaver.runsign=run_sts.run_flag;
        Tcpdataaver.faultsign=run_sts.fault2;

        if(run_sts.fault2 != run_sts.fault1)//5秒 故障保持时间
        {
            if(!run_sts.delay_flg)
            {
                run_sts.delay_cnt=0;
                run_sts.delay_flg=1;
            }
            if(run_sts.delay_cnt>50000)
            {
                run_sts.fault2 = run_sts.fault1;
                run_sts.delay_flg=0;
            }
        }

        if(Uart1.Tx_delay > 100)//485应答10mS延时
        {
            Uart1.Tx_delay=0;
            Scib_Data_Process();
        }

        if(Uart2.Tx_delay > 100)//485应答10mS延时
        {
            Uart2.Tx_delay=0;
            Scic_Data_Process();
        }

        ENRG_Compute(&ENRG_Data);//发电量计算
        WR_Flash((Uint16* )(&ENRG_Data.Enrg));//发电量保存

	}
}

interrupt void EPwm1ISR(void)
{	

	PieCtrlRegs.PIEACK.all = 0x0004;

    if((ScibRegs.SCICTL2.bit.TXEMPTY)&&(!Uart1.Tx_Flag))//485方向控制 发送完成转为接收
        RS485_RX1;
    if((ScicRegs.SCICTL2.bit.TXEMPTY)&&(!Uart2.Tx_Flag))//485方向控制 发送完成转为接收
        RS485_RX2;

	Scib_Check();
	Scic_Check();
	rotor_pos_calc();
	ReadAd();	

/************************全部故障恢复*****************************/
	if((!run_sts.fault1)&&(!run_sts.run_flag))
	{
		rs_time++;
		if(rs_time==10000)
		{
			AC_POWER_ON;
		}

		if(rs_time==20000)
		{
			TZCLR();//IPM上电清除
			reset_status();
			rs_time=0;
		}
	}
	else rs_time=0;
/************************全部故障恢复*****************************/
	


	if(run_sts.run_flag)
	{
	    CtrlProcess();		   //控制参数计算
		if(run_sts.run_flag1)
		{
			EnablePWM;
			run_sts.run_flag1=0;
			WR_En=0x3;
		}	 
		svgendq_calc(&svgen);		                    //SVPWM计算及更新寄存器
		LoadPWM;
	}

    Paramcalc();//参数计算函数

    if(Uart1.Rx_Flag & 0x1)
        Uart1.Tx_delay++;
    if(Uart2.Rx_Flag & 0x1)
        Uart2.Tx_delay++;

    Scib_Data_Tx();
    Scic_Data_Tx();

    run_sts.delay_cnt++;
    if(run_sts.delay_cnt>120000)
        run_sts.delay_cnt=0;

    Uart2.Time_outs++;
    if(Uart2.Time_outs>200000)//20S清零
        Uart2.Time_outs=0;

	EPwm1Regs.ETCLR.bit.INT = 1;	               //clear ETFLG[INT]
}


char  ReadAd(void)
{	
	Uint16 i,Ch[8];
	float temp=0;

	while (AdcRegs.ADCST.bit.INT_SEQ1== 0);//判断 AD是否读完
	AdcRegs.ADCST.bit.INT_SEQ1_CLR = 1;//清除AD标志
   
    Ch[0]=((AdcRegs.ADCRESULT0)>>4);//IA
    Ch[1]=((AdcRegs.ADCRESULT1)>>4);//IB
    Ch[2]=((AdcRegs.ADCRESULT2)>>4);//IC
    Ch[3]=((AdcRegs.ADCRESULT3)>>4);//IDC
    Ch[4]=((AdcRegs.ADCRESULT4)>>4);//
    Ch[5]=((AdcRegs.ADCRESULT5)>>4);//TEMP
    Ch[6]=((AdcRegs.ADCRESULT6)>>4);//
	Ch[7]=((AdcRegs.ADCRESULT7)>>4);//


	Ia		 = Ch[0] * 0.01465 - offset1;
	Ic		 = Ch[1] * 0.01465 - offset2;
    Ib       = - Ia - Ic;

	Idc      = -Ch[3] * 0.01465 + offset3;
	Vtemp 	 = Ch[5] * 0.001465 - 3.0;

	VdcNow   = Ch[4] * 0.17578125;//

    VdcCount&=3;	
	VdcStr[VdcCount++] = VdcNow;

	for(i=0;i<4;i++)
		temp=temp+VdcStr[i];
    Vdc = temp * 0.25; 

    switch(socket_mun)
     {
     case 0:
           socket_ch1[count_t++]=Ia;
           socket_ch1[count_t++]=Ib;
           socket_ch1[count_t++]=Ic;
           socket_ch1[count_t++]=Idc;
           if(count_t==320)
           {
               socket_mun=1;
               count_t=0;
               sign1=1;
           }
           break;
     case 1:
             socket_ch2[count_t++]=Ia;
             socket_ch2[count_t++]=Ib;
             socket_ch2[count_t++]=Ic;
             socket_ch2[count_t++]=Idc;
           if(count_t==320)
           {
               socket_mun=2;
               count_t=0;
               sign2=1;
           }
           break;
     case 2:
             socket_ch3[count_t++]=Ia;
             socket_ch3[count_t++]=Ib;
             socket_ch3[count_t++]=Ic;
             socket_ch3[count_t++]=Idc;
           if(count_t==320)
           {
               socket_mun=3;
               count_t=0;
               sign3=1;
           }
           break;
     case 3:
             socket_ch4[count_t++]=Ia;
             socket_ch4[count_t++]=Ib;
             socket_ch4[count_t++]=Ic;
             socket_ch4[count_t++]=Idc;
           if(count_t==320)
           {
               socket_mun=4;
               count_t=0;
               sign4=1;
           }
           break;
     case 4:
             socket_ch5[count_t++]=Ia;
             socket_ch5[count_t++]=Ib;
             socket_ch5[count_t++]=Ic;
             socket_ch5[count_t++]=Idc;
           if(count_t==320)
           {
               socket_mun=5;
               count_t=0;
               sign5=1;
           }
           break;
     case 5:
             socket_ch6[count_t++]=Ia;
             socket_ch6[count_t++]=Ib;
             socket_ch6[count_t++]=Ic;
             socket_ch6[count_t++]=Idc;
           if(count_t==320)
           {
               socket_mun=6;
               count_t=0;
               sign6=1;
           }
           break;
     case 6:
             socket_ch7[count_t++]=Ia;
             socket_ch7[count_t++]=Ib;
             socket_ch7[count_t++]=Ic;
             socket_ch7[count_t++]=Idc;
           if(count_t==320)
           {
               socket_mun=7;
               count_t=0;
               sign7=1;
           }
           break;
     case 7:
             socket_ch8[count_t++]=Ia;
             socket_ch8[count_t++]=Ib;
             socket_ch8[count_t++]=Ic;
             socket_ch8[count_t++]=Idc;
           if(count_t==320)
           {
               socket_mun=0;
               count_t=0;
               sign8=1;
           }
           break;
     }

	
	if(VdcNow>Vdc_high)//直流过压保护
	{
		run_sts.fault1 |=0x08;
		fault_action();
	}

//	if(VdcNow>500) BRAKE_ON;
//	if(VdcNow<485)	BRAKE_OFF;	

	return(0);  //无故障返回0
}

void CtrlProcess (void)
{
	float temp;
    /*电流克拉克坐标变换*/
    I_clarke.AS     =Ia;      //将实际A相电压采集值送给克拉克函数输入A相
	I_clarke.BS     =Ib;      //将实际B相电压采集值送给克拉克函数输入B相
	I_clarke.CS     =Ic;      //将实际C相电压采集值送给克拉克函数输入C相
      
    clarke_calc(&I_clarke);				   //电流clarke变换
	/*电流帕克坐标变换*/
	I_park.PAlpha  = I_clarke.Valpha;
	I_park.PBeta   = I_clarke.Vbeta;    
	I_park.PAngle  = motor_dat.theta_mech;
					
	park_calc(&I_park);			    //电流PARK变换

//电压外环
	if(!mode_select)
	{
        V_pidreg.Fdb = Vdc;			 //直流电压采集值
        V_pidreg.Ref = 440;  		 //电压外环给定

        temp=V_pidreg.Ref -V_pidreg.Fdb;
        if(temp<-40)
            V_pidreg.Ref =V_pidreg.Fdb-40;
        else if(temp>40)
            V_pidreg.Ref =V_pidreg.Fdb+40;

        pid_reg_calc(&V_pidreg);
        Iq_pidreg.Ref= V_pidreg.Out;//功率（转矩）给定，外环输出指令值
	}
	else
	{
	    //速度外环mode_select=1;
	    if(!motor_dat.pos_cnt) //速度PI计算频率250HZ
	    {
            Speed_pidreg.Fdb=motor_dat.speed;
            pid_reg_calc(&Speed_pidreg);
            Iq_pidreg.Ref= Speed_pidreg.Out;
	    }
	}

    /*内环电流q轴控制*/
    Iq_pidreg.Fdb   = I_park.PQs;
    pid_reg_calc(&Iq_pidreg);
    V_CURR_ADJ.Vq_Pidout=Iq_pidreg.Out;
    /*内环电流d轴控制*/
    Id_pidreg.Ref   =0.0 ; //无功电流
    Id_pidreg.Fdb   = I_park.PDs;
    pid_reg_calc(&Id_pidreg);
    V_CURR_ADJ.Vd_Pidout=Id_pidreg.Out;

    /*前馈解耦*/
    V_CURR_ADJ.Ifdbd = I_park.PDs;
    V_CURR_ADJ.Ifdbq = I_park.PQs;
    V_CURR_ADJ.We= motor_dat.we;
    CurrControl(&V_CURR_ADJ);				    //电流内环PI控制
    /*电流反帕克坐标变换*/
    I_ipark.IPDs    = V_CURR_ADJ.Vd;			 //控制器输出d轴电压
    I_ipark.IPQs    = V_CURR_ADJ.Vq;

    temp=1.0/Vdc;
    I_ipark.IPDs    = I_ipark.IPDs * temp;
    I_ipark.IPQs    = I_ipark.IPQs * temp;
    I_ipark.IPSine  = I_park.PSine;
    I_ipark.IPCosine= I_park.PCosine;
    ipark_calc(&I_ipark);			  //PARK反变换
    /*七段SVPWM*/
    svgen.Ualpha    = I_ipark.IPAlpha;	    //SVPWM输
    svgen.Ubeta     = I_ipark.IPBeta;
}

void Paramcalc(void)
{	
    float temp1,temp2;long temp3;
    temp1 = Vdc * Idc;
    if(run_sts.run_flag)//发电量计算
    {
        temp2 = temp1* 10;
        temp3 =(long)temp2;
        if(temp3>0)
            ENRG_Data.Enrg += temp3;
    }

	if(Dis_Para.Count>Dis_Para.N)
	{

		Dis_Para.Udc_sum_t=Dis_Para.Udc_sum;        Dis_Para.Udc_sum=0;

		Dis_Para.Ia_sum_t =Dis_Para.Ia_sum;         Dis_Para.Ia_sum=0;
		Dis_Para.Ib_sum_t =Dis_Para.Ib_sum;         Dis_Para.Ib_sum=0;
		Dis_Para.Ic_sum_t =Dis_Para.Ic_sum;         Dis_Para.Ic_sum=0;

		Dis_Para.Idc_sum_t=Dis_Para.Idc_sum;    	Dis_Para.Idc_sum=0;

		Dis_Para.Tem_sum_t =Dis_Para.Tem_sum;       Dis_Para.Tem_sum=0;

		Dis_Para.Speed_sum_t= Dis_Para.Speed_sum;	Dis_Para.Speed_sum=0;

		Dis_Para.Count=0;
		Dis_Para.status |=0x01;
	} 
	else
	{

		Dis_Para.Udc_sum+=Vdc;
		Dis_Para.Idc_sum+=Idc;

		Dis_Para.Ia_sum +=Ia;//调零使用		
		Dis_Para.Ic_sum +=Ic;

		Dis_Para.Ib_sum +=Ib * Ib;//显示使用

		Dis_Para.Tem_sum+=Vtemp;

		Dis_Para.Speed_sum += motor_dat.speed;
				
		Dis_Para.Count++;	
	} 	

}

void Paramcalc2(void)
{	
	int i;
	float temp1,temp2;


	Dis_Para.Udc=Dis_Para.Udc_sum_t * Dis_Para.Count_Ratio;
	Dis_Para.Idc=Dis_Para.Idc_sum_t * Dis_Para.Count_Ratio;

	Dis_Para.Ib=sqrt(Dis_Para.Ib_sum_t * Dis_Para.Count_Ratio);

	Dis_Para.P = Dis_Para.Udc * Dis_Para.Idc;

	Dis_Para.Speed = Dis_Para.Speed_sum_t * Dis_Para.Count_Ratio;

	Dis_Para.Tem=Dis_Para.Tem_sum_t * Dis_Para.Count_Ratio;

	R1 = Rt/(Vt-Dis_Para.Tem) * Dis_Para.Tem;  //NTC阻值
	temp2 = R1 * R25_N;
	temp1 = log(temp2) * B5025_N + T25_N;
	temp2 = 1.0f/temp1;
	temp1 = temp2-T0;
	Dis_Para.Tem = temp1;  //温度℃	 

	* Vaver_tcppoint=Dis_Para.Speed;//转速

	i=0;
	Dis_Para.Tx_int[i++] = Dis_Para.Speed * 1.853;//定子电压10x  line Voltage,278V/1500r
	Dis_Para.Tx_int[i++] = Dis_Para.Ib * 10;//定子电流
	Dis_Para.Tx_int[i++] = Dis_Para.Udc * 10;//
	Dis_Para.Tx_int[i++] = Dis_Para.Idc * 10;//直流电流
	Dis_Para.Tx_int[i++] = Dis_Para.Speed;//转速
	Dis_Para.Tx_int[i++] = ENRG_Data.E_Total_Dis * 0.1;//Dis_Para.Speed * 0.06667;//电频率
	Dis_Para.Tx_int[i++] = P_set;//功率设置//Dis_Para.P * 0.01;//输出功率
    Dis_Para.Tx_int[i++] = motor_dat.speed_set;//
    Dis_Para.Tx_int[i++] = Dis_Para.Tem * 10;//温度[8]
    Dis_Para.Tx_int[i++] = Dis_Para.Udc * Dis_Para.Idc *0.01;//功率[9]

    if(!(run_sts.fault2 & 0xfe)) run_sts.fault3=0x1;
    else run_sts.fault3=run_sts.fault2;

    Dis_Para.Tx_int[i++] = run_sts.fault3;//运行状态;//

    Uart2.Tx_Data2[0] = Dis_Para.Speed * 1.0472;//* 10;//角速度
    Uart2.Tx_Data2[1] = Dis_Para.Tx_int[3];//zhiliu电流
    Uart2.Tx_Data2[2] = Dis_Para.Tx_int[2];//zhiliu电压
    Uart2.Tx_Data2[3] = run_sts.fault3;//故障状态
}		

void Scib_Check(void)
{
    if(ScibRegs.SCIRXST.bit.RXRDY)
    {
        Uart1.Rx_Data1[Uart1.Rx_Cnt++]= ScibRegs.SCIRXBUF.bit.RXDT;   // Read data
        if(Uart1.Rx_Data1[0]==0x08)
        {
            Uart1.Rx_Flag = 0x02;//计算超时标志位
            if(Uart1.Rx_Cnt>1)
            {
                if((Uart1.Rx_Data1[1]==0x04)||(Uart1.Rx_Data1[1]==0x05)||(Uart1.Rx_Data1[1]==0x06))
                {
                    if(Uart1.Rx_Cnt == 8)
                    {
                        Uart1.Rx_Flag=0x1;
                        Uart1.Rx_Cnt=0;
                        Uart1.Tx_delay=0;
                        Uart1.Time =0;
                    }
                }
                else    Uart1.Rx_Cnt=0;
            }
        }
        else Uart1.Rx_Cnt=0;
    }
    if(Uart1.Rx_Flag & 0x2)
        Uart1.Time++;
    if(Uart1.Time > 150)//超时15mS
    {
        Uart1.Rx_Cnt=0;
        Uart1.Time=0;
        Uart1.Rx_Flag=0;
    }
}

void Scib_Data_Process(void)
{
    u16 temp;

    Uart1.Rx_Flag=0;
    Uart1.Rx_Data1[8]=Uart1.Rx_Data1[6];
    Uart1.Rx_Data1[9]=Uart1.Rx_Data1[7];

    GetCrcCode(6,Uart1.Rx_Data1);

    if((Uart1.Rx_Data1[8] != Uart1.Rx_Data1[6])||(Uart1.Rx_Data1[9] != Uart1.Rx_Data1[7]))
        Uart1.Rx_Data1[1] = 0;

    switch(Uart1.Rx_Data1[1])
    {
        case 0x04:
                temp = (Uart1.Rx_Data1[2]<<8) + Uart1.Rx_Data1[3];
                if(temp<1000) temp=1000;
                if(temp>1010) temp=1010;
                temp=temp-1000; //寄存器起始地址偏移量

                Uart1.Tx_Data1[2]=Uart1.Rx_Data1[5];//发送寄存器数目
                if(Uart1.Tx_Data1[2]>11)
                    Uart1.Tx_Data1[2]=11;

                int_char(Uart1.Tx_Data1[2],Uart1.Tx_Data1,&Dis_Para.Tx_int[temp]);
                Uart1.Tx_Data1[2] = Uart1.Tx_Data1[2]<<1;//发送字节数目

                Uart1.Tx_Num1 = 3 + Uart1.Tx_Data1[2];
                GetCrcCode(Uart1.Tx_Num1, Uart1.Tx_Data1);
                Uart1.Tx_Num1 = 2 + Uart1.Tx_Num1;//加上校验2字节

                Uart1.Tx_Flag=0x02;
                break;
        case 0x05://开关机
                if(!Uart1.Rx_Data1[4])
                { run_sts.fault1|=0x02;fault_action();Speed_pidreg.Ref=1450;}
                else
                    run_sts.fault1&=0xfffd;
                Uart1.Tx_Flag=0x04;
                break;
        case 0x06://功率，无功电流
                temp=(Uart1.Rx_Data1[2]<<8) + Uart1.Rx_Data1[3];
                if(temp==2100)//0x0834
                {
                    P_set=(Uart1.Rx_Data1[4]<<8) + Uart1.Rx_Data1[5];
                    if(P_set > 100)  P_set=100;
                    if(!mode_select)
                        V_pidreg.OutMax = 0.16 * P_set;
                    else
                        Speed_pidreg.OutMax =0.16 * P_set;
                    Uart1.Tx_Flag=0x04;
                }
                break;
    }
}

void Scib_Data_Tx(void)
{
    if(ScibRegs.SCIRXST.bit.RXERROR)//串口错误复位
        RESET_SCIB();
    if(ScibRegs.SCICTL2.bit.TXRDY)
    {
        if(Uart1.Tx_Flag & 0x06)
            RS485_TX1;
        switch(Uart1.Tx_Flag)
        {
            case 0x02:
                    ScibRegs.SCITXBUF = Uart1.Tx_Data1[Uart1.Tx_Cnt++];
                    if(Uart1.Tx_Cnt==Uart1.Tx_Num1)//11字数据
                    {
                        Uart1.Tx_Cnt=0;
                        Uart1.Tx_Flag=0;
                    }
                    break;
            case 0x04:
                    ScibRegs.SCITXBUF = Uart1.Rx_Data1[Uart1.Tx_Cnt++];
                    if(Uart1.Tx_Cnt&0x08)
                    {
                        Uart1.Tx_Cnt=0;
                        Uart1.Tx_Flag=0;
                    }
                    break;
            default:
                break;
        }
    }
}

void Scic_Check(void)
{
    if(ScicRegs.SCIRXST.bit.RXRDY)
    {
        Uart2.Rx_Data1[Uart2.Rx_Cnt++]= ScicRegs.SCIRXBUF.bit.RXDT;   // Read data
        if(Uart2.Rx_Data1[0]==0x01)
        {
            Uart2.Rx_Flag = 0x2;//超时
            if(Uart2.Rx_Cnt>1)
            {
                if((Uart2.Rx_Data1[1]==0x03)||(Uart2.Rx_Data1[1]==0x05)||(Uart2.Rx_Data1[1]==0x06))
                {
                    if(Uart2.Rx_Cnt == 8)
                    {
                        Uart2.Rx_Flag=0x1;
                        Uart2.Rx_Cnt=0;
                        Uart2.Tx_delay=0;
                        Uart2.Time=0;
                        Uart2.Time_outs=0;
                    }
                }
                else    Uart2.Rx_Cnt=0;
            }
        }
        else Uart2.Rx_Cnt=0;
    }
    if(Uart2.Rx_Flag & 0x2)
        Uart2.Time++;
    if(Uart2.Time > 150)//超时
    {
        Uart2.Rx_Cnt=0;
        Uart2.Time=0;
        Uart2.Rx_Flag=0;
    }
}

void Scic_Data_Process(void)
{
    Uart2.Rx_Flag=0;
    Uart2.Rx_Data1[8]=Uart2.Rx_Data1[6];
    Uart2.Rx_Data1[9]=Uart2.Rx_Data1[7];

    GetCrcCode(6,Uart2.Rx_Data1);

    if((Uart2.Rx_Data1[8] != Uart2.Rx_Data1[6])||(Uart2.Rx_Data1[9] != Uart2.Rx_Data1[7]))
        Uart2.Rx_Data1[1] = 0;

    switch(Uart2.Rx_Data1[1])
    {
        case 0x03:
                int_char(4,Uart2.Tx_Data1,Uart2.Tx_Data2);
                GetCrcCode(11,Uart2.Tx_Data1);
                Uart2.Tx_Flag=0x02;
                break;
        case 0x05://
                if(Uart2.Rx_Data1[3]&0x01)//地址
                {
                    if(Uart2.Rx_Data1[4])//模式选择命令
                        mode_select=0x01;
                    else
                        mode_select=0;
                }
                else
                {
                    if(Uart2.Rx_Data1[4])//开机命令
                        run_sts.fault1 &= 0xfffd;
                    else
                    {
                        run_sts.fault1 |= 0x02;
                        Speed_pidreg.Ref=1450;
                        fault_action();
                    }
                }
                Uart2.Tx_Flag=0x04;
                break;
        case 0x06://转速控制
                motor_dat.speed_set = (Uart2.Rx_Data1[4]<<8) + Uart2.Rx_Data1[5];
                if(motor_dat.speed_set>1480)
                    motor_dat.speed_set=1480;
                Speed_pidreg.Ref = motor_dat.speed_set;
                Uart2.Tx_Flag=0x04;
                break;
    }
}
void Scic_Data_Tx(void)
{
    if(ScicRegs.SCIRXST.bit.RXERROR)//串口错误复位
        RESET_SCIC();
    if(ScicRegs.SCICTL2.bit.TXRDY)
    {
        if(Uart2.Tx_Flag & 0x06)
            RS485_TX2;
        switch(Uart2.Tx_Flag)
        {
            case 0x02:
                    ScicRegs.SCITXBUF = Uart2.Tx_Data1[Uart2.Tx_Cnt++];
                    if(Uart2.Tx_Cnt==13)//4字数据
                    {
                        Uart2.Tx_Cnt=0;
                        Uart2.Tx_Flag=0;
                    }
                    break;
            case 0x04:
                    ScicRegs.SCITXBUF = Uart2.Rx_Data1[Uart2.Tx_Cnt++];
                    if(Uart2.Tx_Cnt&0x08)
                    {
                        Uart2.Tx_Cnt=0;
                        Uart2.Tx_Flag=0;
                    }
                    break;
            default:
                break;
        }
    }
}

void RESET_SCIB(void)
{
    ScibRegs.SCICTL1.bit.SWRESET=0;
    DELAY_US(1);
    ScibRegs.SCICTL1.bit.SWRESET=1;
}

void RESET_SCIC(void)
{
    ScicRegs.SCICTL1.bit.SWRESET=0;
    DELAY_US(1);
    ScicRegs.SCICTL1.bit.SWRESET=1;
}

void int_char(Uint16 len, Uint16 * Dest,Uint16 * Source)
{
    Uint16 i, temp1, temp2;
    for (i = 0; i < len; i++)
    {
        temp1 = (i << 1) + 3;
        temp2 = temp1 +1;
        *(Dest+temp1) = *(Source+i) >> 8;      //高字节在前
        *(Dest+temp2) = *(Source+i) & 0x00ff;
    }
}

void GetCrcCode(Uint16 len, Uint16 * str)
{
    Uint16 hi, lo;
    Uint16 x, j;
    hi = 0xff;
    lo = 0xff;
    for (x = 0; x < len; x++)
    {
        j = lo ^ (*(str + x));
        lo = hi ^ ModbusCRCHi[j];
        hi = ModbusCRCLo[j];
    }
    *(str + len) = lo;
    *(str + len + 1) = hi;
} 

void resetw5300(void)
{
    w5300SET_RST;
	DELAY_US(1000);
	w5300CLEAR_RST;  
	DELAY_US(2000000);
	w5300SET_RST; 
	DELAY_US(1000);  
} 

void fault_action(void)
{
	DisablePWM;
	run_sts.run_flag=0;
	run_sts.run_flag1=0;

	run_sts.fault2=run_sts.fault1;

//	BRAKE_ON;
//	BrakeFlag=1;
}

void reset_status(void)
{
    Id_pidreg.Ui = 0;
    Iq_pidreg.Ui = 0;
    V_pidreg.Ui = 0;
    Speed_pidreg.Ui=0;

    run_sts.run_flag1=1;//pwm使能标志
    run_sts.run_flag=1;//程序运行标志
}

void rotor_pos_calc()
{
    int temp;

	motor_dat.theta_mech = EQep1Regs.QPOSCNT;	//位置
    if(EQep1Regs.QFLG.bit.UTO)//1mS
    {
        motor_dat.pos_last = motor_dat.pos_now;
        motor_dat.pos_now  = EQep1Regs.QPOSLAT;
        EQep1Regs.QCLR.bit.UTO=1;

        temp = motor_dat.pos_now - motor_dat.pos_last;
        if(temp<0)
        {
            if(temp>-9200)//反转
                temp=0;
            else
                temp = temp + motor_dat.encoder_pr;
        }
        else if(temp>800)//反转
            temp=0;
        motor_dat.sum += temp;
        motor_dat.pos_cnt++;
    }
	if(motor_dat.pos_cnt & 0x04)
	{
	    motor_dat.pos_cnt=0;
	    motor_dat.speed = motor_dat.sum * 1.50;//*1000/10000*60/4
	    motor_dat.we = motor_dat.sum * 0.62831853;//*0.1*4*2pi/4 //4*pi*2,4对极电机,电角速度 rad/s
	    motor_dat.sum = 0;
	}
	if(EQep1Regs.QEPSTS.bit.UPEVNT)
	{
	    EQep1Regs.QEPSTS.bit.UPEVNT=1;
	    tst=EQep1Regs.QCPRDLAT;
	}
}
 
void     loopback_tcps(SOCKET s, uint16 port, uint16 mode)
{
   uint32 len;
   unsigned long  * cmdfoint;
   float * valuepoint;
   switch(getSn_SSR(s))                // check SOCKET status
   {                                   // ------------
      case SOCK_ESTABLISHED:           // ESTABLISHED?
         if(getSn_IR(s) & Sn_IR_CON)   // check Sn_IR_CON bit
         {
            setSn_IR(s,Sn_IR_CON);     // clear Sn_IR_CON
         }
         if(s==1)
           tcp_ok=1;
         if((len=getSn_RX_RSR(s)) > 0) // check the size of received data
         {
            recv(s,data_tcprx,len);     // recv
			
			cmdfoint = (unsigned long *)data_tcprx;
			if((* cmdfoint)=='R')
             {
               if(*( cmdfoint+1) == 1)
               {
                 Tcpdataaver.cmdd='R';
				 Tcpdataaver.signn=2;
                 send(s,(uint8 *)( &Tcpdataaver),24);
               }
			   else break;
             }
			 else if((* cmdfoint)=='C')
			 {
			   if(*( cmdfoint+1) == 0)//关机命令
			   {
			       run_sts.fault1 |= 0x02;
			       Speed_pidreg.Ref=1450;
				fault_action();
				Tcpdataaver.cmdd='C';
				Tcpdataaver.signn=9;
			   	send(s,(uint8 *)(&Tcpdataaver),8);
			   }
			   else//开机命令
			   {
			       run_sts.fault1 &= 0xfffd;
                Tcpdataaver.cmdd='C';
				Tcpdataaver.signn=9;
			   	send(s,(uint8 *)(&Tcpdataaver),8);
			   }
			 }	
			 else if((* cmdfoint)=='N')
			 {
			   if(*( cmdfoint+1) == 0)//不可控开始命令
			   {
			       run_sts.fault1 |= 0x10;
				DisablePWM1;
				run_sts.run_flag=0;
				run_sts.fault2=run_sts.fault1;
				//BRAKE_ON;
				//BrakeFlag=1;
	
				Tcpdataaver.cmdd='N';
				Tcpdataaver.signn=9;
			   	send(s,(uint8 *)(&Tcpdataaver),8);
			   }
			   else//不可控停止命令
			   {
			       run_sts.fault1 &= 0xffef;
                Tcpdataaver.cmdd='N';
				Tcpdataaver.signn=9;
			   	send(s,(uint8 *)(&Tcpdataaver),8);
			   }
			    
			  }
              else if((* cmdfoint)=='M')
			  { 
			     valuepoint =(float *)data_tcprx;
			     if(*(cmdfoint+1)==1)
				  {
				   V_pidreg.OutMax = * (valuepoint + 3);

                   Tcpdatatest.cmd1 = 'M';
			       Tcpdatatest.sign1=  10;
                   send(s,(uint8 *)(&Tcpdatatest),8);
				  }
			     else 
			     { 
//			      Mppt_enable=0;
                  Tcpdatatest.cmd1 = 'M';
				  Tcpdatatest.sign1=  9;
                  send(s,(uint8 *)(&Tcpdatatest),8);
				  }
			  }
			  else if(* cmdfoint=='P')
			  {
			      valuepoint =(float *)data_tcprx;
			      if(*(cmdfoint+1)==1)
				  {
				  	V_pidreg.OutMax=* (valuepoint + 3) * 0.16;//0.01*Iq
				    Tcpdatatest.cmd1 = 'P';
			        Tcpdatatest.sign1=  9;
                    send(s,(uint8 *)(&Tcpdatatest),8);
				  }
			  
			  }
              else if((* cmdfoint)=='S')
			  {
			     if(*(cmdfoint+1)==1)
			     {
			       Tcpdatatest.cmd1 = 'S';
			       Tcpdatatest.sign1=  15;
			       Tcpdatatest.value1[0]=Ia;
				   Tcpdatatest.value1[1]=Ib;
				   Tcpdatatest.value1[2]=Ic;
				   Tcpdatatest.value1[3]=I_clarke.Valpha;
				   Tcpdatatest.value1[4]=I_clarke.Vbeta;
				   Tcpdatatest.value1[5]=motor_dat.theta_mech;
                   Tcpdatatest.value1[6]=I_park.PSine;
				   Tcpdatatest.value1[7]=I_park.PCosine;
				   Tcpdatatest.value1[8]=I_park.PDs;
				   Tcpdatatest.value1[9]=I_park.PQs;
				   Tcpdatatest.value1[10]=V_CURR_ADJ.Vd;
				   Tcpdatatest.value1[11]=V_CURR_ADJ.Vq;
				   Tcpdatatest.value1[12]=svgen.Ualpha ;
				   Tcpdatatest.value1[13]=svgen.Ubeta;
				   Tcpdatatest.value1[14]=svgen.Ta;
				   Tcpdatatest.value1[15]=svgen.Tb;
				   Tcpdatatest.value1[16]=svgen.Tc;
                   send(s,(uint8 *)(&Tcpdatatest),80);
			       }  
			      else if(*(cmdfoint+1)==2)
				   {
				    valuepoint =(float *)data_tcprx;
				    Id_pidreg.Kp = * (valuepoint + 3);
				    Iq_pidreg.Kp = * (valuepoint + 3);
				    Id_pidreg.Ki = * (valuepoint + 4);
				    Iq_pidreg.Ki = * (valuepoint + 4);


				    if(Id_pidreg.Kp > 20.0) 
				     {
				     Id_pidreg.Kp = 20.0;
                     Iq_pidreg.Kp = 20.0;
					 }
				   if(Id_pidreg.Ki > 0.005 )  
				     {
				     Id_pidreg.Ki = 0.005 ;
				     Iq_pidreg.Ki = 0.005 ;
					 }
				    Tcpdatatest.cmd1 = 'S';
			        Tcpdatatest.sign1=  14; 
				    send(s,(uint8 *)(&Tcpdatatest),8);
				   }
			     }
         }
         break;
                                       // ---------------
   case SOCK_CLOSE_WAIT:               // PASSIVE CLOSED
         disconnect(s);                // disconnect 
         break;
                                       // --------------
   case SOCK_CLOSED:                   // CLOSED
      close(s);                        // close the SOCKET
      socket(s,Sn_MR_TCP,port,mode);   // open the SOCKET  
      break;
                                       // ------------------------------
   case SOCK_INIT:                     // The SOCKET opened with TCP mode
      listen(s);                       // listen to any connection request from "TCP CLIENT"
      ////printf("%d : LOOPBACK_TCPS(%d) Started.\r\n",s,port);
      break;
   default:
      break;
   }
} 

void c46_DOL()
{
	int i,DI1;
	int data1=6,data2=1;

	CS1L;
	DELAY_US(5);
	CS1H;
	DELAY_US(5);

	for(i=0;i<3;i++)
	{
		DI1 =(0x04>>i) & data1 ;
		if(DI1) 
			DI1H;
		else 
			DI1L;
		DELAY_US(1);
		CLK1H;
		DELAY_US(4);
		CLK1L;
		DELAY_US(3);
	}

	for(i=0;i<7;i++)
	{
		DI1 =(0x40>>i) & data2 ;
		if(DI1)
			DI1H;
		else
			DI1L;
		DELAY_US(1);
		CLK1H;
		DELAY_US(4);
		CLK1L;
		DELAY_US(3);
	}
}   

void WR_Flash(Uint16* x)
{Uint16 *p,data[8],i;
    p=x;
    for(i=0;i<4;i++)
    {
        data[i*2]=*(p+i);
        data[i*2+1]=(*(p+i))>>8;
    }
    if((WR_En & 0x3)&&(run_sts.fault1 & 0x7fff))
    {
        WriteData(data,80,8);
        WR_En =0;
    }
}

void ENRG_Compute(Energy_handle E)
{int64 temp;

    temp = E->Enrg * E->Enrg_k;// 单位: 10wh
    E->E_Total_Dis = temp;
}

void I2C_Operation(void)
{Uint16 i,data[128],*p,temp;

    ReadData(data,0,128);
    temp=0;
    for(i=0;i<8;i++)
        temp +=data[i];
    if(temp==2040)//EEPROM空片检测
    {
        for(i=0;i<16;i++)
            data[i]=0;
        for(i=0;i<8;i++)
        {
            WriteData(data,i*16,16);//M24c02  每页大小为16字节   AT24c02每页为8字节  需要修改
            DELAY_US(5000);
        }
    }
    else
    {
        for(i=0;i<64;i++)
        {
            temp=i<<1;
            data[temp] +=data[temp+1]<<8;
        }
        for(i=1;i<64;i++)
        {
            temp=i*2;
            data[i] =data[temp];
        }
        /******电量数据******/
        p=(Uint16 *)(&ENRG_Data.Enrg);//dsp按照16位编址
        for(i=0;i<4;i++)
            *(p+i)= data[i+40];
    }
}

void InitI2C(void)
{
 I2caRegs.I2CMDR.bit.IRS =0;
 I2caRegs.I2CSAR = 0x0050;      // Slave address - EEPROM control code
 I2caRegs.I2CPSC.all = 9;           // Prescaler - need 7-12 Mhz on module clk
 I2caRegs.I2CCLKL = 15;         // NOTE: must be non zero
 I2caRegs.I2CCLKH = 15;         // NOTE: must be non zero
 I2caRegs.I2CIER.all = 0x00;        // Enable SCD & ARDY interrupts

 I2caRegs.I2CMDR.bit.IRS = 1;   // Take I2C out of reset
}


void InitI2CGpio()
{
 EALLOW;

 GpioCtrlRegs.GPBPUD.bit.GPIO32 = 0;    // Enable pull-up for GPIO32 (SDAA)
 GpioCtrlRegs.GPBPUD.bit.GPIO33 = 0;       // Enable pull-up for GPIO33 (SCLA)

 GpioCtrlRegs.GPBQSEL1.bit.GPIO32 = 3;  // Asynch input GPIO32 (SDAA)
 GpioCtrlRegs.GPBQSEL1.bit.GPIO33 = 3;  // Asynch input GPIO33 (SCLA)

 GpioCtrlRegs.GPBMUX1.bit.GPIO32 = 1;   // Configure GPIO32 for SDAA operation
 GpioCtrlRegs.GPBMUX1.bit.GPIO33 = 1;   // Configure GPIO33 for SCLA operation

 EDIS;
}

Uint16  I2C_xrdy()
{
 Uint16 t;
 t = I2caRegs.I2CSTR.bit.XRDY;
 return t;
}

Uint16  I2C_rrdy()
{
    Uint16  t;
    t = I2caRegs.I2CSTR.bit.RRDY;
    return t;
}

Uint16 WriteData(Uint16 *Wdata, Uint16 RomAddress, Uint16 number)
{
   Uint16 i;
   if (I2caRegs.I2CSTR.bit.BB == 1)
   {
      return I2C_BUS_BUSY_ERROR;
   }
   while(!I2C_xrdy());
   I2caRegs.I2CSAR = 0x50;
   I2caRegs.I2CCNT = number + 1;
   I2caRegs.I2CDXR = RomAddress;
   I2caRegs.I2CMDR.all = 0x6E20;
   for (i=0; i<number; i++)
   {
      while(!I2C_xrdy());
      I2caRegs.I2CDXR = *Wdata;
      Wdata++;
      if (I2caRegs.I2CSTR.bit.NACK == 1)
          return    I2C_BUS_BUSY_ERROR;
   }
   return I2C_SUCCESS;
}

Uint16 ReadData(Uint16  *RamAddr, Uint16    RomAddress, Uint16 number)
{
   Uint16  i,Temp;

   if (I2caRegs.I2CSTR.bit.BB == 1)
   {
       return I2C_BUS_BUSY_ERROR;
   }
   while(!I2C_xrdy());
   I2caRegs.I2CSAR = 0x50;
   I2caRegs.I2CCNT = 1;
   I2caRegs.I2CDXR = RomAddress;
   I2caRegs.I2CMDR.all = 0x6620;
   if (I2caRegs.I2CSTR.bit.NACK == 1)
        return  I2C_BUS_BUSY_ERROR;
   DELAY_US(50);
   while(!I2C_xrdy());
   I2caRegs.I2CSAR = 0x50;
   I2caRegs.I2CCNT = number;
   I2caRegs.I2CMDR.all = 0x6C20;
   if (I2caRegs.I2CSTR.bit.NACK == 1)
        return  I2C_BUS_BUSY_ERROR;
   for(i=0;i<number;i++)
   {
      while(!I2C_rrdy());
      Temp = I2caRegs.I2CDRR;
      if (I2caRegs.I2CSTR.bit.NACK == 1)
          return    I2C_BUS_BUSY_ERROR;
      *RamAddr = Temp;
      RamAddr++;
   }
   return I2C_SUCCESS;
}

Uint16 ModbusCRCHi[]=
{
0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,0x01,0xc0,0x80,0x41,0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,
0x00,0xc1,0x81,0x40,0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,0x01,0xc0,0x80,0x41,0x00,0xc1,0x81,0x40,
0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,0x01,0xc0,0x80,0x41,
0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,0x00,0xc1,0x81,0x40,0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,
0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,0x01,0xc0,0x80,0x41,0x00,0xc1,0x81,0x40,0x00,0xc1,0x81,0x40,
0x01,0xc0,0x80,0x41,0x01,0xc0,0x80,0x41,0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,0x00,0xc1,0x81,0x40,
0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,0x01,0xc0,0x80,0x41,0x00,0xc1,0x81,0x40,0x00,0xc1,0x81,0x40,
0x01,0xc0,0x80,0x41,0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,0x01,0xc0,0x80,0x41,0x00,0xc1,0x81,0x40,
0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,0x01,0xc0,0x80,0x41,0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,
0x00,0xc1,0x81,0x40,0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,
0x01,0xc0,0x80,0x41,0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,0x00,0xc1,0x81,0x40,0x00,0xc1,0x81,0x40,
0x01,0xc0,0x80,0x41,0x01,0xc0,0x80,0x41,0x00,0xc1,0x81,0x40,0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,
0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,0x01,0xc0,0x80,0x41,0x00,0xc1,0x81,0x40
};


Uint16 ModbusCRCLo[]=
{
0x00,0xc0,0xc1,0x01,0xc3,0x03,0x02,0xc2,0xc6,0x06,0x07,0xc7,0x05,0xc5,0xc4,0x04,0xcc,0x0c,0x0d,0xcd,
0x0f,0xcf,0xce,0x0e,0x0a,0xca,0xcb,0x0b,0xc9,0x09,0x08,0xc8,0xd8,0x18,0x19,0xd9,0x1b,0xdb,0xda,0x1a,
0x1e,0xde,0xdf,0x1f,0xdd,0x1d,0x1c,0xdc,0x14,0xd4,0xd5,0x15,0xd7,0x17,0x16,0xd6,0xd2,0x12,0x13,0xd3,
0x11,0xd1,0xd0,0x10,0xf0,0x30,0x31,0xf1,0x33,0xf3,0xf2,0x32,0x36,0xf6,0xf7,0x37,0xf5,0x35,0x34,0xf4,
0x3c,0xfc,0xfd,0x3d,0xff,0x3f,0x3e,0xfe,0xfa,0x3a,0x3b,0xfb,0x39,0xf9,0xf8,0x38,0x28,0xe8,0xe9,0x29,
0xeb,0x2b,0x2a,0xea,0xee,0x2e,0x2f,0xef,0x2d,0xed,0xec,0x2c,0xe4,0x24,0x25,0xe5,0x27,0xe7,0xe6,0x26,
0x22,0xe2,0xe3,0x23,0xe1,0x21,0x20,0xe0,0xa0,0x60,0x61,0xa1,0x63,0xa3,0xa2,0x62,0x66,0xa6,0xa7,0x67,
0xa5,0x65,0x64,0xa4,0x6c,0xac,0xad,0x6d,0xaf,0x6f,0x6e,0xae,0xaa,0x6a,0x6b,0xab,0x69,0xa9,0xa8,0x68,
0x78,0xb8,0xb9,0x79,0xbb,0x7b,0x7a,0xba,0xbe,0x7e,0x7f,0xbf,0x7d,0xbd,0xbc,0x7c,0xb4,0x74,0x75,0xb5,
0x77,0xb7,0xb6,0x76,0x72,0xb2,0xb3,0x73,0xb1,0x71,0x70,0xb0,0x50,0x90,0x91,0x51,0x93,0x53,0x52,0x92,
0x96,0x56,0x57,0x97,0x55,0x95,0x94,0x54,0x9c,0x5c,0x5d,0x9d,0x5f,0x9f,0x9e,0x5e,0x5a,0x9a,0x9b,0x5b,
0x99,0x59,0x58,0x98,0x88,0x48,0x49,0x89,0x4b,0x8b,0x8a,0x4a,0x4e,0x8e,0x8f,0x4f,0x8d,0x4d,0x4c,0x8c,
0x44,0x84,0x85,0x45,0x87,0x47,0x46,0x86,0x82,0x42,0x43,0x83,0x41,0x81,0x80,0x40
}; 

