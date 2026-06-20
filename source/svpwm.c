#include "DSP2833x_Device.h" 
#include <math.h>
void clarke_calc(CLARKE_handle v)
{
    v->Valpha = v->AS;
    v->Vbeta  = (v->BS - v->CS) * 0.57735027;
}
void park_calc(PARK_handle v)
{  
 	v->PAngle	= v->PAngle * 0.002513 + v->PInitangle;//2*pi*4/2500/4,
	v->PCosine 	= cos(v->PAngle);
	v->PSine		= sin(v->PAngle);
	v->PDs		= v->PAlpha * v->PCosine + v->PBeta  * v->PSine ;
	v->PQs = v->PBeta  * v->PCosine - v->PAlpha * v->PSine ;

}

void ipark_calc(IPARK_handle v)
{
	v->IPAlpha  = v->IPDs * v->IPCosine - v->IPQs * v->IPSine;
	v->IPBeta   = v->IPDs * v->IPSine   + v->IPQs * v->IPCosine;
}

void pid_reg_calc(PIDREG_handle v)
{	
    // Compute the error
    v->Err = v->Ref - v->Fdb;
    // Compute the proportional output
    v->Up = v->Kp*v->Err;

    // Compute the integral output
    v->Ui = v->Ui + v->Ki*v->Up ;
    
    // Compute the pre-saturated output
    v->OutPreSat = v->Up + v->Ui ;   
    
    // Saturate the output
    if (v->OutPreSat > v->OutMax)                   
      {
      	v->Out =  v->OutMax;
		v->Ui = v->OutMax - v->Up;
	  }
    else 
      if (v->OutPreSat < v->OutMin)
       {
        v->Out =  v->OutMin;  
		v->Ui = v->OutMin - v->Up;
	   } 
      else
        v->Out = v->OutPreSat;                           
}

void  CurrControl(Curr_handle v)	            //电流内环控制
{
// 这里取测量电流参考方向为网侧流向逆变器的方向为正方向
	v->Vd = v->We * v->Lm*v->Ifdbq - v->Vd_Pidout;
	v->Vq = -v->We * v->Lm * v->Ifdbd + 0.2 * v->We - v->Vq_Pidout;	//Wf=0.2;
}



/*****************************************************/
/*  Sign_   1    2    3    4    5    6               */
/*                                                   */
/*                                                   */
/*                                                   */
/* Sector   2    6    1    4    3    5               */
/*                                                   */
/*                                                   */
/*****************************************************/

void svgendq_calc(SVGENDQ_handle v)
{float Va,Vb,Vc,t1,t2; Uint16 Sign_ = 0;  
																
    Va = v->Ubeta*1.7320508 ;
    Vb = -0.8660254*v->Ubeta + 1.5*v->Ualpha ;    // 0.8660254 = sqrt(3)/2 
    Vc = -0.8660254*v->Ubeta - 1.5*v->Ualpha ;    // 0.8660254 = sqrt(3)/2

// 60 degree Sign_ determination
    if (Va > 0)
       Sign_ = 1; 
    if (Vb > 0)
       Sign_ = Sign_ + 2;
    if (Vc > 0)   
       Sign_ = Sign_ + 4;
    
    if (Sign_==0)        // Sign_ 0: this is special case for (Ualpha,Ubeta) = (0,0)
      {
       v->Ta = 0.5;
       v->Tb = 0.5;
       v->Tc = 0.5;
      }
    if (Sign_==1)       // Sign_ 1: t1=Z and t2=Y (abc ---> Tb,Ta,Tc)
      {
       t1 = -Vb;
       t2 = -Vc;

	   if(1.0 < (t1+t2))
	     {
		  t1= t1/(t1+t2);
		  t2=1.0-t1;
	     }

       v->Tb = (1.0-t1-t2)/2.0;                      // tbon = (1-t1-t2)/2
       v->Ta = v->Tb+t1;                             // taon = tbon+t1
       v->Tc = v->Ta+t2;                             // tcon = taon+t2
      }
    else if (Sign_==2)   // Sign_ 2: t1=Y and t2=-X (abc ---> Ta,Tc,Tb)
      {
       t1 = -Vc;
       t2 = -Va;

	   if(1.0<(t1+t2))
	     {
		  t1= t1/(t1+t2);
		  t2= 1.0-t1;
	     }

       v->Ta = (1.0-t1-t2)/2.0;                      // taon = (1-t1-t2)/2
       v->Tc = v->Ta+t1;                             // tcon = taon+t1
       v->Tb = v->Tc+t2;                             // tbon = tcon+t2
      }      
    else if (Sign_==3)   // Sign_ 3: t1=-Z and t2=X (abc ---> Ta,Tb,Tc)
      {
       t1 = Vb;
       t2 = Va;

	   if(1.0 < (t1+t2))
	     {
		  t1= t1/(t1+t2);
		  t2= 1.0-t1;
	     }

       v->Ta = (1.0-t1-t2)/2.0;                      // taon = (1-t1-t2)/2
       v->Tb = v->Ta+t1;                             // tbon = taon+t1
       v->Tc = v->Tb+t2;                             // tcon = tbon+t2
      }   
    else if (Sign_==4)   // Sign_ 4: t1=-X and t2=Z (abc ---> Tc,Tb,Ta)
      {
       t1 = -Va;
       t2 = -Vb;

	   if(1.0<(t1+t2))
	     {
		  t1= t1/(t1+t2);
		  t2= 1.0-t1;
	     }

       v->Tc = (1.0-t1-t2)/2.0;                      // tcon = (1-t1-t2)/2
       v->Tb = v->Tc+t1;                             // tbon = tcon+t1
       v->Ta = v->Tb+t2;                             // taon = tbon+t2
      }   
    else if (Sign_==5)   // Sign_ 5: t1=X and t2=-Y (abc ---> Tb,Tc,Ta)
      {
       t1 = Va;
       t2 = Vc;

	   if(1.0 < (t1+t2))
	     {
		  t1= t1/(t1+t2);
		  t2= 1.0-t1;
	     }

       v->Tb = (1.0-t1-t2)/2.0;                      // tbon = (1-t1-t2)/2
       v->Tc = v->Tb+t1;                             // tcon = tbon+t1
       v->Ta = v->Tc+t2;                             // taon = tcon+t2
      }   
    else if (Sign_==6)   // Sign_ 6: t1=-Y and t2=-Z (abc ---> Tc,Ta,Tb)
      {
       t1 = Vc;
       t2 = Vb;

	   if(1.0 < (t1+t2))
	     {
		  t1= t1/(t1+t2);
		  t2= 1.0-t1;
	     }

       v->Tc = (1.0-t1-t2)/2.0;                      // tcon = (1-t1-t2)/2
       v->Ta = v->Tc+t1;                             // taon = tcon+t1
       v->Tb = v->Ta+t2;                             // tbon = taon+t2 
      }

}


