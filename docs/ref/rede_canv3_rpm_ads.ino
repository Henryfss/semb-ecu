#include <ESP32CAN.h>
#include <CAN_config.h>
#include <driver/can.h>
#include <Wire.h>
#include <Adafruit_ADS1015.h>
/* the variable name CAN_cfg is fixed, do not change */




Adafruit_ADS1115 ads(0x48);
CAN_device_t CAN_cfg;

int frpm,ftensao,frpmcorreto,velocidade,inttensaofinal,pacotes=0,pacotesdesp=0;
int intrpm1,intrpm2,imgvelocidade,inttensao1,inttensao2,quantia,barratensao;
String srpm1, srpm2,dataDisplay,stensao1,stensao2;
float adc0,adc1,adc2,resistencia0,resistencia1,resistencia2,celsius0,celsius1,celsius2,rfloat0,rfloat1,rfloat2,floatfinalrpm,floatfinaltensao;

void setup() {
delay(5000);

Serial2.begin(9600);
/* set CAN pins and baudrate */
CAN_cfg.speed=CAN_SPEED_1000KBPS; //trocar e testar 10, 20, 50, 100, 125, 250, 500 e 1MBPS
CAN_cfg.tx_pin_id = GPIO_NUM_25;//12 ou 25
CAN_cfg.rx_pin_id = GPIO_NUM_35;//14 ou 35
/* create a queue for CAN receiving */ 
CAN_cfg.rx_queue = xQueueCreate(2,sizeof(CAN_frame_t));
//initialize CAN Module


ESP32Can.CANInit();
ads.begin();
}

void loop() {
CAN_frame_t rx_frame;
can_message_t message;
//receive next CAN frame from queue

if(xQueueReceive(CAN_cfg.rx_queue,&rx_frame, 3*portTICK_PERIOD_MS)==pdTRUE){ 

//do stuff!
if(rx_frame.FIR.B.FF==CAN_frame_std){}
//printf("New standard frame");
//else
//printf("New extended frame");

if(rx_frame.FIR.B.RTR==CAN_RTR){}

/*printf(" RTR from 0x%08x, DLC %d\r\n",rx_frame.MsgID, rx_frame.FIR.B.DLC);
else{
printf(" from 0x%08x, DLC %d\n",rx_frame.MsgID, rx_frame.FIR.B.DLC);
for(int i = 0; i < 8; i++){
printf("%d\t", rx_frame.data.u8[i]);
    }    
  }*/

if(rx_frame.MsgID==345 || rx_frame.MsgID==596 || rx_frame.MsgID==513 || rx_frame.MsgID==857 || rx_frame.MsgID==1089){
srpm1 = String(rx_frame.data.u8[0]);   
srpm2 = String(rx_frame.data.u8[1]);

stensao1 = String(rx_frame.data.u8[4]);
stensao2 = String(rx_frame.data.u8[5]); 
  
intrpm1 = srpm1.toInt();
intrpm2 = srpm2.toInt();

inttensao1 = stensao1.toInt();
inttensao2 = stensao2.toInt();

frpm = (( intrpm2 * 256) + intrpm1);
ftensao = (( inttensao2 * 256) + inttensao1);



floatfinaltensao = ftensao*0.0625;
inttensaofinal = floatfinaltensao+0;
velocidade = 0.03855*frpm;

dataDisplay = "t0.txt=\"" + String(velocidade) + "\"";//atualiza a velocidade
Serial2.print(dataDisplay);
Serial2.write(0xff);
Serial2.write(0xff);
Serial2.write(0xff);

quantia=0;
quantia = map (velocidade,0,200,-1,14);//barra velocidade 0 a 27


if(quantia <=4){
  for (int i=0; i<=quantia; i++){
  dataDisplay = "p"+String(i)+".pic=1";
  Serial2.print(dataDisplay);
  Serial2.write(0xff);
  Serial2.write(0xff);
  Serial2.write(0xff);
    }
  }
if(quantia>4 && quantia <= 9){
  for (int i=0; i<=4; i++){
  dataDisplay = "p"+String(i)+".pic=1";
  Serial2.print(dataDisplay);
  Serial2.write(0xff);
  Serial2.write(0xff);
  Serial2.write(0xff);}
  for (int i=5; i<=quantia; i++){
  dataDisplay = "p"+String(i)+".pic=0";
  Serial2.print(dataDisplay);
  Serial2.write(0xff);
  Serial2.write(0xff);
  Serial2.write(0xff);}
  }
if(quantia>9 && quantia <= 14){
  for (int i=0; i<=4; i++){
  dataDisplay = "p"+String(i)+".pic=1";
  Serial2.print(dataDisplay);
  Serial2.write(0xff);
  Serial2.write(0xff);
  Serial2.write(0xff);}
  for (int i=5; i<=9; i++){
  dataDisplay = "p"+String(i)+".pic=0";
  Serial2.print(dataDisplay);
  Serial2.write(0xff);
  Serial2.write(0xff);
  Serial2.write(0xff);}
  for (int i=10; i<=quantia; i++){
  dataDisplay = "p"+String(i)+".pic=2";
  Serial2.print(dataDisplay);
  Serial2.write(0xff);
  Serial2.write(0xff);
  Serial2.write(0xff);}
  }
  
for (int i=quantia+1; i<=14; i++){
dataDisplay = "p"+String(i)+".pic=3";
Serial2.print(dataDisplay);
Serial2.write(0xff);
Serial2.write(0xff);
Serial2.write(0xff);}

dataDisplay = "t1.txt=\"" + String(floatfinaltensao,1) + "\"";//atualiza a tensao
Serial2.print(dataDisplay);
Serial2.write(0xff);
Serial2.write(0xff);
Serial2.write(0xff);

barratensao = map (inttensaofinal,70,113,0,100);
dataDisplay = "j0.val=" + String(barratensao);//atualiza a barra da tensao
Serial2.print(dataDisplay);
Serial2.write(0xff);
Serial2.write(0xff);
Serial2.write(0xff);

dataDisplay = "t2.txt=\"" + String(barratensao) +"%"+ "\"";//atualiza a barra da tensao
Serial2.print(dataDisplay);
Serial2.write(0xff);
Serial2.write(0xff);
Serial2.write(0xff);
pacotes = pacotes +1;
}  
else{
  pacotesdesp++;
  dataDisplay = "t12.txt=\"" + String(pacotesdesp)+ "\"";//atualiza a barra da tensao
Serial2.print(dataDisplay);
Serial2.write(0xff);
Serial2.write(0xff);
Serial2.write(0xff);
  }

adc0 = ads.readADC_SingleEnded(0); //valor maximo 26480
adc1 = ads.readADC_SingleEnded(1); //valor maximo 26480
adc2 = ads.readADC_SingleEnded(2); //valor maximo 26480

adc0 = map (adc0,0,26480,26480,0);
adc1 = map (adc1,0,26480,26480,0);
adc2 = map (adc2,0,26480,26480,0);


resistencia0= (26480/adc0) - 1; 
resistencia1= (26480/adc1) - 1; 
resistencia2= (26480/adc2) - 1; 

rfloat0= 10/resistencia0; 
rfloat1= 10/resistencia1; 
rfloat2= 10/resistencia2; 

celsius0 = resisparacelsius(rfloat0);
celsius1 = resisparacelsius(rfloat1);
celsius2 = resisparacelsius(rfloat2);

dataDisplay = "t5.txt=\"" + String(celsius0,0) + "\"";//atualiza a temperatura
Serial2.print(dataDisplay);
Serial2.write(0xff);
Serial2.write(0xff);
Serial2.write(0xff);

dataDisplay = "t7.txt=\"" + String(celsius1,0) + "\"";//atualiza a temperatura
Serial2.print(dataDisplay);
Serial2.write(0xff);
Serial2.write(0xff);
Serial2.write(0xff);

dataDisplay = "t9.txt=\"" + String(celsius2,0) + "\"";//atualiza a temperatura
Serial2.print(dataDisplay);
Serial2.write(0xff);
Serial2.write(0xff);
Serial2.write(0xff);


dataDisplay = "t11.txt=\"" + String(pacotes) + "\"";//atualiza a barra da tensao
Serial2.print(dataDisplay);
Serial2.write(0xff);
Serial2.write(0xff);
Serial2.write(0xff);
 
}
//delay(100);
}
//===========================FUNCOES======================================
float resisparacelsius(float resistencia){
float steinhart;
steinhart = resistencia / 10; // (R/Ro)
steinhart = log(steinhart); // ln(R/Ro)
steinhart /= 3950; // 1/B * ln(R/Ro)
steinhart += 1.0 / (25 + 273.15); // + (1/To)
steinhart = 1.0 / steinhart; // Invert
steinhart -= 273.15; // convert to C
return steinhart;
}

void luzes(int quantia){
if(quantia <=4){
  for (int i=0; i<=quantia; i++){
  dataDisplay = "p"+String(i)+".pic=\"" + "1" + "\"";
  Serial2.print(dataDisplay);
  Serial2.write(0xff);
  Serial2.write(0xff);
  Serial2.write(0xff);
    }
  }
if(quantia>4 && quantia <= 9){
  for (int i=0; i<=4; i++){
  dataDisplay = "p"+String(i)+".pic=\"" + "1" + "\"";
  Serial2.print(dataDisplay);
  Serial2.write(0xff);
  Serial2.write(0xff);
  Serial2.write(0xff);}
  for (int i=5; i<=quantia; i++){
  dataDisplay = "p"+String(i)+".pic=\"" + "0" + "\"";
  Serial2.print(dataDisplay);
  Serial2.write(0xff);
  Serial2.write(0xff);
  Serial2.write(0xff);}
  }
if(quantia>9 && quantia <= 14){
  for (int i=0; i<=4; i++){
  dataDisplay = "p"+String(i)+".pic=\"" + "1" + "\"";
  Serial2.print(dataDisplay);
  Serial2.write(0xff);
  Serial2.write(0xff);
  Serial2.write(0xff);}
  for (int i=5; i<=9; i++){
  dataDisplay = "p"+String(i)+".pic=\"" + "0" + "\"";
  Serial2.print(dataDisplay);
  Serial2.write(0xff);
  Serial2.write(0xff);
  Serial2.write(0xff);}
  for (int i=10; i<=quantia; i++){
  dataDisplay = "p"+String(i)+".pic=\"" + "2" + "\"";
  Serial2.print(dataDisplay);
  Serial2.write(0xff);
  Serial2.write(0xff);
  Serial2.write(0xff);}
  }
for (int i=quantia+1; i<=14; i++){
dataDisplay = "p"+String(i)+".pic=\"" + "3" + "\"";
Serial2.print(dataDisplay);
Serial2.write(0xff);
Serial2.write(0xff);
Serial2.write(0xff);}
}
  
