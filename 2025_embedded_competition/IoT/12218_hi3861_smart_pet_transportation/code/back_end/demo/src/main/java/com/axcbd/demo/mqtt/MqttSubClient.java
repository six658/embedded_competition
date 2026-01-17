package com.axcbd.demo.mqtt;

import lombok.extern.slf4j.Slf4j;
import org.eclipse.paho.client.mqttv3.MqttClient;
import org.eclipse.paho.client.mqttv3.MqttException;
import org.springframework.stereotype.Component;

@Slf4j
@Component
public class MqttSubClient {

    public MqttSubClient(MqttPushClient mqttPushClient){
        subScribeDataPublishTopic();
    }


    private void subScribeDataPublishTopic(){
        //订阅test_queue主题
//        subscribe("test_queue");
//        subscribe("smartroom/report/temp-humi");
//        subscribe("smartroom/report/gas");
//        subscribe("smartroom/report/rain");
//        subscribe("smartroom/report/light");
//        subscribe("smartroom/report/people");
//        subscribe("smartroom/report/distance");
        subscribe("pet/report/waterlevel");
        subscribe("pet/report/temp-humi");
        subscribe("pet/report/mpu6050");

    }

    /**
     * 订阅某个主题，qos默认为0
     *
     * @param topic
     */
    public void subscribe(String topic) {

        subscribe(topic, 0);
    }

    /**
     * 订阅某个主题
     *
     * @param topic 主题名
     * @param qos
     */
    public void subscribe(String topic, int qos) {
        try {
            MqttClient client = MqttPushClient.getClient();
            if (client == null) return;
            client.subscribe(topic, qos);
            log.info("Subscribe Topic:{}",topic);
        } catch (MqttException e) {
            e.printStackTrace();
        }
    }

}