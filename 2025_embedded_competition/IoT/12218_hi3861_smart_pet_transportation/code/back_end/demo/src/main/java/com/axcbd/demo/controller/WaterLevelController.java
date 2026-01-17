package com.axcbd.demo.controller;


import com.axcbd.demo.dto.response.ApiResponse;
import com.axcbd.demo.model.WaterLevel;
import com.axcbd.demo.repository.WaterLevelRepository;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.http.ResponseEntity;
import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.PathVariable;
import org.springframework.web.bind.annotation.RequestMapping;
import org.springframework.web.bind.annotation.RestController;

import java.util.List;

@RestController
@RequestMapping("/waterlevel")
public class WaterLevelController {

    @Autowired
    private WaterLevelRepository waterLevelRepository;

    @GetMapping("/latest/{n}")
    public ResponseEntity<ApiResponse<?>> getLatestNWaterLevel(@PathVariable int n){
        List<WaterLevel>  list = waterLevelRepository.findTopNByCreatedAtDesc(n);
        return ResponseEntity.ok(new ApiResponse<>(list));
    }

}
