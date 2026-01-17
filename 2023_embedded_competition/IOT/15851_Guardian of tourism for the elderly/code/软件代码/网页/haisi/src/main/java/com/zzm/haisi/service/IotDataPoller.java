package com.zzm.haisi.service;

import com.zzm.haisi.pojo.IotData;
import com.zzm.haisi.service.IotDataService;
import com.zzm.haisi.controller.IotDataWebSocketController;
import org.springframework.scheduling.annotation.Scheduled;
import org.springframework.stereotype.Component;
import javax.annotation.PostConstruct;

@Component
public class IotDataPoller {

    private final IotDataService iotDataService;
    private final IotDataWebSocketController webSocketController;

    private long lastDataId;

    public IotDataPoller(IotDataService iotDataService, IotDataWebSocketController webSocketController) {
        this.iotDataService = iotDataService;
        this.webSocketController = webSocketController;
    }

    @PostConstruct
    public void initialize() {
        IotData latestData = iotDataService.getLatestRecord();
        lastDataId = latestData != null ? latestData.getId() : 0;
    }

    @Scheduled(fixedRate = 1000)
    public void pollDatabase() {
        IotData latestData = iotDataService.getLatestRecord();
        if (latestData != null && latestData.getId() != lastDataId) {
            System.out.println("New data received!");
            webSocketController.sendIotDataUpdate(latestData);
            lastDataId = latestData.getId();
        }
    }
}

