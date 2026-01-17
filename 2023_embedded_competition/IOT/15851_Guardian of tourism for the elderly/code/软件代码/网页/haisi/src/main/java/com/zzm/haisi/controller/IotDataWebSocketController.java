package com.zzm.haisi.controller;

import com.zzm.haisi.dao.IotDataRepository;
import com.zzm.haisi.service.IotDataService;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.messaging.handler.annotation.MessageMapping;
import org.springframework.messaging.handler.annotation.SendTo;
import org.springframework.messaging.simp.SimpMessagingTemplate;
import org.springframework.stereotype.Controller;
import com.zzm.haisi.pojo.IotData;
import org.springframework.web.bind.annotation.GetMapping;

import java.util.List;

@Controller
public class IotDataWebSocketController {

    private final SimpMessagingTemplate template;
    private final IotDataService iotDataService;  // 引入IotDataService
    private final IotDataRepository iotDataRepository;

    @Autowired
    public IotDataWebSocketController(SimpMessagingTemplate template, IotDataService iotDataService,IotDataRepository iotDataRepository) {
        this.template = template;
        this.iotDataService = iotDataService; // 初始化IotDataService
        this.iotDataRepository=iotDataRepository;
    }

    @MessageMapping("/iotdata")
    @SendTo("/topic/iotdata")
    public IotData sendLatestData() {

        System.out.println(iotDataService.getLatestRecord());
        return iotDataService.getLatestRecord();
    }

    // Method to send Iot data update whenever a new record is saved
    public void sendIotDataUpdate(IotData iotData) {
        System.out.println(iotData);
        template.convertAndSend("/topic/iotdata", iotData);
    }

}

