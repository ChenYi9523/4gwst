
#include "glb.h"
#include "net4g_work.h"
#include "mqtt.h"
#include "string.h"
#include "stdio.h"
#include "utils_hmac.h"


MQTT_CB mqtt;
Token_CB token;

char tempdata[8]={'+',' ','/','?','%','#','&','='};
char URLdata[8][3]={"%2B","%20","%2F","%3F","%25","%23","%26","%3D"};

void URL_encode(char *data, int data_len, char *outdata)
{
	int i,j,k;

	i=j=k=0;

	for(i=0;i<data_len;i++){                  //轮询每个字节
		for(j=0;j<8;j++){                     //每个字节对比8次
			if(data[i] == tempdata[j]){       //如果是特殊字符，进入if
				break;                        //主动跳出for
			}
		}
		if(j<8){                              //是特殊字符
			memcpy(&outdata[k],URLdata[j],3);
			k+=3;
		}else{                                //不是特殊字符
			outdata[k] = data[i];
			k++;
		}
	}
}

void MQTT_Init(void)
{
	memset(&mqtt,0,sizeof(mqtt));
	sprintf(mqtt.ClientID,CLIENT_ID);
	sprintf(mqtt.UserName,USER_NAME);

	// base64_decode(DEVICESECRET,(unsigned char *)token.decodekey);
	// sprintf(token.StringForSignature,"%s\nsha1\nproducts/%s/devices/%s\n2018-10-31",UNIX,PRODUCTID,DEVICENAME);
	// utils_hmac_sha1_hex(token.StringForSignature,strlen(token.StringForSignature),token.signtemp,token.decodekey,strlen(token.decodekey));
	// base64_encode((unsigned char *)token.signtemp,token.sign,strlen(token.signtemp));
	// sprintf(token.res,"products/%s/devices/%s",PRODUCTID,DEVICENAME);
	// URL_encode(token.sign,strlen(token.sign),token.signURL);
	// URL_encode(token.res,strlen(token.res),token.resURL);
	// sprintf(mqtt.PassWard,"version=2018-10-31&res=%s&et=%s&method=sha1&sign=%s",token.resURL,UNIX,token.signURL);
	sprintf(mqtt.PassWard,PASSWORD);
	mqtt.MessageID = 1;
}
/**
 * @brief 连接MQTT服务器
 * @param keepalive 保持连接时间，单位秒
*/
void MQTT_Connect(unsigned int keepalive)
{
	mqtt.MessageID = 1;
	mqtt.Fixed_len = 1;
	mqtt.Variable_len = 10;
	mqtt.Payload_len = 2 + strlen(CLIENT_ID) + 2 + strlen(USER_NAME) + 2 + strlen(PASSWORD);
	mqtt.Reamining_len = mqtt.Variable_len + mqtt.Payload_len;

	mqtt.buff[0] = 0x10;
	do{
		if(mqtt.Reamining_len/128 == 0){     //不需要进位
			mqtt.buff[mqtt.Fixed_len] = mqtt.Reamining_len;
		}else{                               //需要进位
			mqtt.buff[mqtt.Fixed_len] = (mqtt.Reamining_len%128)|0x80;
		}
		mqtt.Fixed_len++;
		mqtt.Reamining_len = mqtt.Reamining_len/128;
	}while(mqtt.Reamining_len);

	mqtt.buff[mqtt.Fixed_len] = 0x00;
	mqtt.buff[mqtt.Fixed_len+1] = 0x04;
	mqtt.buff[mqtt.Fixed_len+2] = 0x4D;
	mqtt.buff[mqtt.Fixed_len+3] = 0x51;
	mqtt.buff[mqtt.Fixed_len+4] = 0x54;
	mqtt.buff[mqtt.Fixed_len+5] = 0x54;
	mqtt.buff[mqtt.Fixed_len+6] = 0x04;
	mqtt.buff[mqtt.Fixed_len+7] = 0xC2;
	mqtt.buff[mqtt.Fixed_len+8] = keepalive/256;
	mqtt.buff[mqtt.Fixed_len+9] = keepalive%256;

	mqtt.buff[mqtt.Fixed_len+10] = strlen(CLIENT_ID)/256;
	mqtt.buff[mqtt.Fixed_len+11] = strlen(CLIENT_ID)%256;
	memcpy(&mqtt.buff[mqtt.Fixed_len+12],CLIENT_ID,strlen(CLIENT_ID));

	mqtt.buff[mqtt.Fixed_len+12+strlen(CLIENT_ID)] = strlen(USER_NAME)/256;
	mqtt.buff[mqtt.Fixed_len+13+strlen(CLIENT_ID)] = strlen(USER_NAME)%256;
	memcpy(&mqtt.buff[mqtt.Fixed_len+14+strlen(CLIENT_ID)],USER_NAME,strlen(USER_NAME));

	mqtt.buff[mqtt.Fixed_len+14+strlen(CLIENT_ID)+strlen(USER_NAME)] = strlen(PASSWORD)/256;
	mqtt.buff[mqtt.Fixed_len+15+strlen(CLIENT_ID)+strlen(USER_NAME)] = strlen(PASSWORD)%256;
	memcpy(&mqtt.buff[mqtt.Fixed_len+16+strlen(CLIENT_ID)+strlen(USER_NAME)],PASSWORD,strlen(PASSWORD));

	mqtt.lenth = mqtt.Fixed_len + mqtt.Variable_len + mqtt.Payload_len;

	Net4G_Tx_Queue_InputData(mqtt.buff, mqtt.lenth);

	my_printf("[sys]connectack\r");
	for(int i=0;i<mqtt.lenth;i++){
		my_printf("%02X ",mqtt.buff[i]);
	}

}
/**
 * @brief 连接MQTT服务器遗嘱消息
 * @param keepalive 保持连接时间，单位秒
 * @param willretain 是否保留遗嘱消息
 * @param willqs 遗嘱消息质量等级
 * @param clean 是否清除会话
*/
void MQTT_ConnectWill(unsigned int keepalive, unsigned char willretain, unsigned char willqs, unsigned char clean)
{
	mqtt.Fixed_len = 1;
	mqtt.Variable_len = 10;
	mqtt.Payload_len = 2 + strlen(mqtt.ClientID) + 2 + strlen(mqtt.WillTopic) + 2 + strlen(mqtt.WillData) + 2 + strlen(mqtt.UserName) + 2 + strlen(mqtt.PassWard);
	mqtt.Reamining_len = mqtt.Variable_len + mqtt.Payload_len;

	mqtt.buff[0] = 0x10;
	do{
		if(mqtt.Reamining_len/128 == 0){     //不需要进位
			mqtt.buff[mqtt.Fixed_len] = mqtt.Reamining_len;
		}else{                               //需要进位
			mqtt.buff[mqtt.Fixed_len] = (mqtt.Reamining_len%128)|0x80;
		}
		mqtt.Fixed_len++;
		mqtt.Reamining_len = mqtt.Reamining_len/128;
	}while(mqtt.Reamining_len);

	mqtt.buff[mqtt.Fixed_len] = 0x00;
	mqtt.buff[mqtt.Fixed_len+1] = 0x04;
	mqtt.buff[mqtt.Fixed_len+2] = 0x4D;
	mqtt.buff[mqtt.Fixed_len+3] = 0x51;
	mqtt.buff[mqtt.Fixed_len+4] = 0x54;
	mqtt.buff[mqtt.Fixed_len+5] = 0x54;
	mqtt.buff[mqtt.Fixed_len+6] = 0x04;
	mqtt.buff[mqtt.Fixed_len+7] = 0xC4|(willretain<<5)|(willqs<<3)|(clean<<1);
	mqtt.buff[mqtt.Fixed_len+8] = keepalive/256;
	mqtt.buff[mqtt.Fixed_len+9] = keepalive%256;

	mqtt.buff[mqtt.Fixed_len+10] = strlen(mqtt.ClientID)/256;
	mqtt.buff[mqtt.Fixed_len+11] = strlen(mqtt.ClientID)%256;
	memcpy(&mqtt.buff[mqtt.Fixed_len+12],mqtt.ClientID,strlen(mqtt.ClientID));

	mqtt.buff[mqtt.Fixed_len+12+strlen(mqtt.ClientID)] = strlen(mqtt.WillTopic)/256;
	mqtt.buff[mqtt.Fixed_len+13+strlen(mqtt.ClientID)] = strlen(mqtt.WillTopic)%256;
	memcpy(&mqtt.buff[mqtt.Fixed_len+14+strlen(mqtt.ClientID)],mqtt.WillTopic,strlen(mqtt.WillTopic));


	mqtt.buff[mqtt.Fixed_len+14+strlen(mqtt.ClientID)+strlen(mqtt.WillTopic)] = strlen(mqtt.WillData)/256;
	mqtt.buff[mqtt.Fixed_len+15+strlen(mqtt.ClientID)+strlen(mqtt.WillTopic)] = strlen(mqtt.WillData)%256;
	memcpy(&mqtt.buff[mqtt.Fixed_len+16+strlen(mqtt.ClientID)+strlen(mqtt.WillTopic)],mqtt.WillData,strlen(mqtt.WillData));

	mqtt.buff[mqtt.Fixed_len+16+strlen(mqtt.ClientID)+strlen(mqtt.WillTopic)+strlen(mqtt.WillData)] = strlen(mqtt.UserName)/256;
	mqtt.buff[mqtt.Fixed_len+17+strlen(mqtt.ClientID)+strlen(mqtt.WillTopic)+strlen(mqtt.WillData)] = strlen(mqtt.UserName)%256;
	memcpy(&mqtt.buff[mqtt.Fixed_len+18+strlen(mqtt.ClientID)+strlen(mqtt.WillTopic)+strlen(mqtt.WillData)],mqtt.UserName,strlen(mqtt.UserName));

	mqtt.buff[mqtt.Fixed_len+18+strlen(mqtt.ClientID)+strlen(mqtt.WillTopic)+strlen(mqtt.WillData)+strlen(mqtt.UserName)] = strlen(mqtt.PassWard)/256;
	mqtt.buff[mqtt.Fixed_len+19+strlen(mqtt.ClientID)+strlen(mqtt.WillTopic)+strlen(mqtt.WillData)+strlen(mqtt.UserName)] = strlen(mqtt.PassWard)%256;
	memcpy(&mqtt.buff[mqtt.Fixed_len+20+strlen(mqtt.ClientID)+strlen(mqtt.WillTopic)+strlen(mqtt.WillData)+strlen(mqtt.UserName)],mqtt.PassWard,strlen(mqtt.PassWard));

	mqtt.lenth = mqtt.Fixed_len + mqtt.Variable_len + mqtt.Payload_len;
}

int8_t MQTT_CONNACK(unsigned char *rxdata, unsigned int rxdata_len)
{
	if((rxdata_len == 4)&&(rxdata[0] == 0x20)){

	}else{
		return -1;
	}

	return rxdata[3];
}

//void MQTT_DISCONNECT(void)
//{
//	mqtt.buff[0] = 0xE0;
//	mqtt.buff[1] = 0x00;
//	mqtt.lenth = 2;
//}


/**
 * @brief 订阅MQTT主题
 * @param topic 主题名称
 * @param Qs 质量等级
*/
void MQTT_SUBSCRIBE(char *topic, char Qs)
{
	mqtt.Fixed_len = 1;
	mqtt.Variable_len = 2;
	mqtt.Payload_len = 2 + strlen(topic) + 1;
	mqtt.Reamining_len = mqtt.Variable_len + mqtt.Payload_len;

	mqtt.buff[0] = 0x82;
	do{
		if(mqtt.Reamining_len/128 == 0){     //不需要进位
			mqtt.buff[mqtt.Fixed_len] = mqtt.Reamining_len;
		}else{                               //需要进位
			mqtt.buff[mqtt.Fixed_len] = (mqtt.Reamining_len%128)|0x80;
		}
		mqtt.Fixed_len++;
		mqtt.Reamining_len = mqtt.Reamining_len/128;
	}while(mqtt.Reamining_len);

	mqtt.buff[mqtt.Fixed_len] = mqtt.MessageID/256;
	mqtt.buff[mqtt.Fixed_len+1] = mqtt.MessageID%256;
	mqtt.MessageID++;
	if(mqtt.MessageID == 0)
		mqtt.MessageID =1;

	mqtt.buff[mqtt.Fixed_len+2] = strlen(topic)/256;
	mqtt.buff[mqtt.Fixed_len+3] = strlen(topic)%256;
	memcpy(&mqtt.buff[mqtt.Fixed_len+4],topic,strlen(topic));

	mqtt.buff[mqtt.Fixed_len+4+strlen(topic)] = Qs;

	mqtt.lenth = mqtt.Fixed_len + mqtt.Variable_len + mqtt.Payload_len;

}

/**
 * @brief 订阅MQTT主题确认包
 * @param rxdata 接收数据
 * @param rxdata_len 接收数据长度
 * @return int8_t 确认结果，非0：成功；0：失败
*/
int8_t MQTT_SUBACK(unsigned char *rxdata, unsigned int rxdata_len)
{
	if((rxdata_len == 5)&&(rxdata[0] == 0x90)){

	}else{
		return -1;
	}

	return rxdata[4];
}
/**
 * @brief 取消订阅MQTT主题
 * @param topic 主题名称
*/
void MQTT_UNSUBSCRIBE(char *topic)
{
	mqtt.Fixed_len = 1;
	mqtt.Variable_len = 2;
	mqtt.Payload_len = 2 + strlen(topic);
	mqtt.Reamining_len = mqtt.Variable_len + mqtt.Payload_len;

	mqtt.buff[0] = 0xA2;
	do{
		if(mqtt.Reamining_len/128 == 0){     //不需要进位
			mqtt.buff[mqtt.Fixed_len] = mqtt.Reamining_len;
		}else{                               //需要进位
			mqtt.buff[mqtt.Fixed_len] = (mqtt.Reamining_len%128)|0x80;
		}
		mqtt.Fixed_len++;
		mqtt.Reamining_len = mqtt.Reamining_len/128;
	}while(mqtt.Reamining_len);

	mqtt.buff[mqtt.Fixed_len] = mqtt.MessageID/256;
	mqtt.buff[mqtt.Fixed_len+1] = mqtt.MessageID%256;
	mqtt.MessageID++;
	if(mqtt.MessageID == 0)
		mqtt.MessageID =1;

	mqtt.buff[mqtt.Fixed_len+2] = strlen(topic)/256;
	mqtt.buff[mqtt.Fixed_len+3] = strlen(topic)%256;
	memcpy(&mqtt.buff[mqtt.Fixed_len+4],topic,strlen(topic));

	mqtt.lenth = mqtt.Fixed_len + mqtt.Variable_len + mqtt.Payload_len;
}

/**
 * @brief 取消订阅MQTT主题确认包
 * @param rxdata 接收数据
 * @param rxdata_len 接收数据长度
 * @return int8_t 确认结果，非0：成功；0：失败
*/
int8_t MQTT_UNSUBACK(unsigned char *rxdata, unsigned int rxdata_len)
{
	if((rxdata_len == 4)&&(rxdata[0] == 0xB0)){

	}else{
		return -1;
	}

	return 0;
}

/**
 * @brief 发送MQTT PINGREQ 报文
*/
void MQTT_PINGREQ(void)
{
	mqtt.buff[0] = 0xC0;
	mqtt.buff[1] = 0x00;
	mqtt.lenth = 2;
}

/**
 * @brief 处理MQTT PINGRESP 报文
 * @param rxdata 接收数据
 * @param rxdata_len 接收数据长度
 * @return int8_t 确认结果，非0：成功；0：失败
*/
int8_t MQTT_PINGRESP(unsigned char *rxdata, unsigned int rxdata_len)
{
	if((rxdata_len == 2)&&(rxdata[0] == 0xD0)){

	}else{
		return -1;
	}

	return 0;
}

void MQTT_PUBLISH0(char retain,char *topic, unsigned char *data, unsigned int data_len)
{
//	int i;
	mqtt.Fixed_len = 1;
	mqtt.Variable_len = 2 + strlen(topic);
	mqtt.Payload_len = strlen((const char *)data);
	mqtt.Reamining_len = mqtt.Variable_len + mqtt.Payload_len;

	mqtt.buff[0] = 0x30|(retain<<0);
	do{
		if(mqtt.Reamining_len/128 == 0){     //不需要进位
			mqtt.buff[mqtt.Fixed_len] = mqtt.Reamining_len;
		}else{                               //需要进位
			mqtt.buff[mqtt.Fixed_len] = (mqtt.Reamining_len%128)|0x80;
		}
		mqtt.Fixed_len++;
		mqtt.Reamining_len = mqtt.Reamining_len/128;
	}while(mqtt.Reamining_len);

	mqtt.buff[mqtt.Fixed_len+0] = strlen(topic)/256;
	mqtt.buff[mqtt.Fixed_len+1] = strlen(topic)%256;
	memcpy(&mqtt.buff[mqtt.Fixed_len+2],topic,strlen(topic));
	memcpy(&mqtt.buff[mqtt.Fixed_len+2+strlen(topic)],data,strlen((const char *)data));

	mqtt.lenth = mqtt.Fixed_len + mqtt.Variable_len + mqtt.Payload_len;

	// my_printf("[MQTT TX RAW] len=%d : ", mqtt.lenth);
	// for(i = 0; i < mqtt.lenth; i++) {
	// 	my_printf("%c", mqtt.buff[i]);
	// }
	// my_printf("\n");

}

void MQTT_PUBLISH1(char dup, char retain,char *topic, unsigned char *data, unsigned int data_len)
{
	mqtt.Fixed_len = 1;
	mqtt.Variable_len = 2 + strlen(topic) +2;
	mqtt.Payload_len = data_len;
	mqtt.Reamining_len = mqtt.Variable_len + mqtt.Payload_len;

	mqtt.buff[0] = 0x32|(dup<<3)|(retain<<0);
	do{
		if(mqtt.Reamining_len/128 == 0){     //不需要进位
			mqtt.buff[mqtt.Fixed_len] = mqtt.Reamining_len;
		}else{                               //需要进位
			mqtt.buff[mqtt.Fixed_len] = (mqtt.Reamining_len%128)|0x80;
		}
		mqtt.Fixed_len++;
		mqtt.Reamining_len = mqtt.Reamining_len/128;
	}while(mqtt.Reamining_len);

	mqtt.buff[mqtt.Fixed_len+0] = strlen(topic)/256;
	mqtt.buff[mqtt.Fixed_len+1] = strlen(topic)%256;
	memcpy(&mqtt.buff[mqtt.Fixed_len+2],topic,strlen(topic));

	mqtt.buff[mqtt.Fixed_len+2+strlen(topic)] = mqtt.MessageID/256;
	mqtt.buff[mqtt.Fixed_len+3+strlen(topic)] = mqtt.MessageID%256;
	mqtt.MessageID++;
	if(mqtt.MessageID == 0)
		mqtt.MessageID = 1;

	memcpy(&mqtt.buff[mqtt.Fixed_len+4+strlen(topic)],data,data_len);

	mqtt.lenth = mqtt.Fixed_len + mqtt.Variable_len + mqtt.Payload_len;
}

void MQTT_PUBLISH2(char dup, char retain,char *topic, unsigned char *data, unsigned int data_len)
{
	mqtt.Fixed_len = 1;
	mqtt.Variable_len = 2 + strlen(topic) +2;
	mqtt.Payload_len = data_len;
	mqtt.Reamining_len = mqtt.Variable_len + mqtt.Payload_len;

	mqtt.buff[0] = 0x34|(dup<<3)|(retain<<0);
	do{
		if(mqtt.Reamining_len/128 == 0){     //不需要进位
			mqtt.buff[mqtt.Fixed_len] = mqtt.Reamining_len;
		}else{                               //需要进位
			mqtt.buff[mqtt.Fixed_len] = (mqtt.Reamining_len%128)|0x80;
		}
		mqtt.Fixed_len++;
		mqtt.Reamining_len = mqtt.Reamining_len/128;
	}while(mqtt.Reamining_len);

	mqtt.buff[mqtt.Fixed_len+0] = strlen(topic)/256;
	mqtt.buff[mqtt.Fixed_len+1] = strlen(topic)%256;
	memcpy(&mqtt.buff[mqtt.Fixed_len+2],topic,strlen(topic));

	mqtt.buff[mqtt.Fixed_len+2+strlen(topic)] = mqtt.MessageID/256;
	mqtt.buff[mqtt.Fixed_len+3+strlen(topic)] = mqtt.MessageID%256;
	mqtt.MessageID++;
	if(mqtt.MessageID == 0)
		mqtt.MessageID = 1;

	memcpy(&mqtt.buff[mqtt.Fixed_len+4+strlen(topic)],data,data_len);

	mqtt.lenth = mqtt.Fixed_len + mqtt.Variable_len + mqtt.Payload_len;
}

int8_t MQTT_ProcessPUBLISH(unsigned char *rxdata, unsigned int rxdata_len, unsigned char *qs, unsigned int *messageid)
{
	char i;
	int topic_len;
	int data_len;

	if((rxdata[0]&0xF0) == 0x30){
		for(i=1;i<5;i++){
			if((rxdata[i]&0x80) == 0x00)
				break;
		}
		switch(rxdata[0]&0x06){
			case 0x00:
						*qs = 0;
						*messageid = 0;
						topic_len = rxdata[1+i]*256 + rxdata[1+i+1];
						data_len = rxdata_len - 1 - i - 2 - topic_len;
						memset(mqtt.topic,0,TOPIC_SIZE);
						memset(mqtt.data,0,DATR_SIZE);
						memcpy(mqtt.topic,&rxdata[1+i],topic_len+2);
						mqtt.data[0] = data_len/256;
						mqtt.data[1] = data_len%256;
						memcpy(&mqtt.data[2],&rxdata[1+i+2+topic_len],data_len);
						break;
			case 0x02:
						*qs = 1;
						topic_len = rxdata[1+i]*256 + rxdata[1+i+1];
						*messageid = rxdata[1+i+2+topic_len]*256 + rxdata[1+i+2+topic_len+1];
						data_len = rxdata_len - 1 - i - 2 - topic_len - 2;
						memset(mqtt.topic,0,TOPIC_SIZE);
						memset(mqtt.data,0,DATR_SIZE);
						memcpy(mqtt.topic,&rxdata[1+i],topic_len+2);
						mqtt.data[0] = data_len/256;
						mqtt.data[1] = data_len%256;
						memcpy(&mqtt.data[2],&rxdata[1+i+2+topic_len+2],data_len);
						break;
			case 0x04:
						*qs = 2;
						topic_len = rxdata[1+i]*256 + rxdata[1+i+1];
						*messageid = rxdata[1+i+2+topic_len]*256 + rxdata[1+i+2+topic_len+1];
						data_len = rxdata_len - 1 - i - 2 - topic_len - 2;
						memset(mqtt.topic,0,TOPIC_SIZE);
						memset(mqtt.data,0,DATR_SIZE);
						memcpy(mqtt.topic,&rxdata[1+i],topic_len+2);
						mqtt.data[0] = data_len/256;
						mqtt.data[1] = data_len%256;
						memcpy(&mqtt.data[2],&rxdata[1+i+2+topic_len+2],data_len);
						break;
		}
	}else{
		return -1;
	}
	return 0;
}

void MQTT_PUBACK(unsigned int messageid)
{
	mqtt.buff[0] = 0x40;
	mqtt.buff[1] = 0x02;
	mqtt.buff[2] = messageid/256;
	mqtt.buff[3] = messageid%256;

	mqtt.lenth = 4;
}

int8_t MQTT_ProcessPUBACK(unsigned char *rxdata, unsigned int rxdata_len, unsigned int *messageid)
{
	if((rxdata_len == 4)&&(rxdata[0] == 0x40)){
		*messageid = rxdata[2]*256 + rxdata[3];
	}else{
		return -1;
	}

	return 0;
}

void MQTT_PUBREC(unsigned int messageid)
{
	mqtt.buff[0] = 0x50;
	mqtt.buff[1] = 0x02;
	mqtt.buff[2] = messageid/256;
	mqtt.buff[3] = messageid%256;

	mqtt.lenth = 4;
}

int8_t MQTT_ProcessPUBREC(unsigned char *rxdata, unsigned int rxdata_len, unsigned int *messageid)
{
	if((rxdata_len == 4)&&(rxdata[0] == 0x50)){
		*messageid = rxdata[2]*256 + rxdata[3];
	}else{
		return -1;
	}

	return 0;
}

void MQTT_PUBREL(unsigned int messageid)
{
	mqtt.buff[0] = 0x62;
	mqtt.buff[1] = 0x02;
	mqtt.buff[2] = messageid/256;
	mqtt.buff[3] = messageid%256;

	mqtt.lenth = 4;
}
// 处理PUBREL消息
int8_t MQTT_ProcessPUBREL(unsigned char *rxdata, unsigned int rxdata_len, unsigned int *messageid)
{
	if((rxdata_len == 4)&&(rxdata[0] == 0x62)){
		*messageid = rxdata[2]*256 + rxdata[3];
	}else{
		return -1;
	}

	return 0;
}

void MQTT_PUBCOMP(unsigned int messageid)
{
	mqtt.buff[0] = 0x70;
	mqtt.buff[1] = 0x02;
	mqtt.buff[2] = messageid/256;
	mqtt.buff[3] = messageid%256;

	mqtt.lenth = 4;
}

int8_t MQTT_ProcessPUBCOMP(unsigned char *rxdata, unsigned int rxdata_len, unsigned int *messageid)
{
	if((rxdata_len == 4)&&(rxdata[0] == 0x70)){
		*messageid = rxdata[2]*256 + rxdata[3];
	}else{
		return -1;
	}

	return 0;
}



