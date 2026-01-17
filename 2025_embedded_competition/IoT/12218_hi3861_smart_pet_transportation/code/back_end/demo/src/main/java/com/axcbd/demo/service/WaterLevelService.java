package com.axcbd.demo.service;

import com.axcbd.demo.model.WaterLevel;
import com.axcbd.demo.repository.WaterLevelRepository;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Service;

import java.time.Instant;
import java.time.ZoneId;
import java.time.ZonedDateTime;
import java.util.Date;
import java.util.List;

@Service
public class WaterLevelService {

    @Autowired
    private WaterLevelRepository waterLevelRepository;

    public List<WaterLevel> getLatestNWaterLevel(int n)
    {
        return waterLevelRepository.findTopNByCreatedAtDesc(n);
    }

    public void saveWaterLevel(WaterLevel waterLevel){
        ZonedDateTime beijingTime = ZonedDateTime.now(ZoneId.of("Asia/Shanghai"));
        Instant instant = beijingTime.toInstant();
        Date date = Date.from(instant);
        waterLevel.setCreatedAt(date);
        waterLevelRepository.save(waterLevel);
    }
}
