package com.axcbd.demo.controller;

import com.axcbd.demo.dto.response.ApiResponse;
import com.axcbd.demo.model.Temperature;
import com.axcbd.demo.service.TemperatureService;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.http.ResponseEntity;
import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.PathVariable;
import org.springframework.web.bind.annotation.RequestMapping;
import org.springframework.web.bind.annotation.RestController;

import java.util.List;

@RestController
@RequestMapping("/temperature")
public class TemperatureController {

    @Autowired
    private TemperatureService temperatureService;

    @GetMapping("latest/{n}")
    public ResponseEntity<ApiResponse<?>> getLatestNTemperature(@PathVariable int n){
        List<Temperature> list = temperatureService.getLatestNTemperature(n);
        return ResponseEntity.ok(new ApiResponse<>(list));
    }
}
