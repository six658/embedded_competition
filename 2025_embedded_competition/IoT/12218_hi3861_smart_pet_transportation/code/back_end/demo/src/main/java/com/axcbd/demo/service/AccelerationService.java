package com.axcbd.demo.service;

import com.axcbd.demo.model.Acceleration;
import com.axcbd.demo.repository.AccelerationRepository;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Service;

import java.time.Instant;
import java.time.ZoneId;
import java.time.ZonedDateTime;
import java.util.Date;
import java.util.List;

@Service
public class AccelerationService {

    @Autowired
    private AccelerationRepository accelerationRepository;

    public List<Acceleration> getLatestNAccelerations(int n) {
        return accelerationRepository.findTopNByCreatedAtDesc(n);
    }

    public void saveAcceleration(Acceleration acceleration) {
        ZonedDateTime beijingTime = ZonedDateTime.now(ZoneId.of("Asia/Shanghai"));
        Instant instant = beijingTime.toInstant();
        Date date = Date.from(instant);
        acceleration.setCreatedAt(date);
        accelerationRepository.save(acceleration);
    }
}
