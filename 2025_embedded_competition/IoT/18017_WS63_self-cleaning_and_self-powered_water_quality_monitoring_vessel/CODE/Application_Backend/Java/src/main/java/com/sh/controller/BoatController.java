package com.sh.controller;

import com.sh.pojo.Result;
import com.sh.utils.UdpServer;
import lombok.extern.slf4j.Slf4j;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.RequestMapping;
import org.springframework.web.bind.annotation.RestController;

@Slf4j
@RestController
@RequestMapping("/boat")
public class BoatController {

    //    private final UdpReceiverService udpService;
//
//    public BoatController(UdpReceiverService udpService) {
//        this.udpService = udpService;
//    }
//
//    @GetMapping("/api/data")
//    public String getData() {
//        return udpService.getLatestData();
//    }
    @Autowired
    private UdpServer udpReceiver;

    @GetMapping("/sensor")
    public Result getUdpData() {
        String message = udpReceiver.getMesage();
        return Result.success(message);
    }
}
