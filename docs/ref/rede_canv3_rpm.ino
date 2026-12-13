#include <ESP32CAN.h>
#include <CAN_config.h>
#include <driver/can.h>
/* the variable name CAN_cfg is fixed, do not change */
CAN_device_t CAN_cfg;

int frpm;//variaveis finais da can
int intrpm1,intrpm2;//variaveis intermediarias da can
int imgvelocidade;//diversos
String srpm1, srpm2;//variaveis intermediarias da can
String dataDisplay;//diversos


void setup() {
Serial2.begin(9600);
//Serial.println("iotsharing.com CAN demo");
/* set CAN pins and baudrate */
CAN_cfg.speed=CAN_SPEED_1000KBPS; //trocar e testar 10, 20, 50, 100, 125, 250, 500 e 1MBPS
CAN_cfg.tx_pin_id = GPIO_NUM_25;//12 ou 25
CAN_cfg.rx_pin_id = GPIO_NUM_35;//14 ou 35
/* create a queue for CAN receiving */
CAN_cfg.rx_queue = xQueueCreate(10,sizeof(CAN_frame_t));
//initialize CAN Module
ESP32Can.CANInit();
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
}

if(rx_frame.MsgID==128){
srpm1 = String(rx_frame.data.u8[4]);
srpm2 = String(rx_frame.data.u8[5]);
intrpm1 = srpm1.toInt();
intrpm2 = srpm2.toInt();
frpm = (( intrpm2 * 256) + intrpm1);
if(intrpm1 == 0 && intrpm2 ==0){frpm=0;}
else {frpm = 65792 - frpm;}


dataDisplay = "t0.txt=\"" + String(frpm) + "\"";//atualiza a velocidade
Serial2.print(dataDisplay);
Serial2.write(0xff);
Serial2.write(0xff);
Serial2.write(0xff);

imgvelocidade = map (frpm,0,8000,27,0);//barra velocidade 0 a 27
dataDisplay = "t0.pic=" + String(imgvelocidade);//atualiza a imagem da barra
Serial2.print(dataDisplay);
Serial2.write(0xff);
Serial2.write(0xff);
Serial2.write(0xff);
}

delay(100);
}
