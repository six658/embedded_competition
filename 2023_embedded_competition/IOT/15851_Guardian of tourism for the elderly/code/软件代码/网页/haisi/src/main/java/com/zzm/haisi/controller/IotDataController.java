package com.zzm.haisi.controller;

import com.zzm.haisi.dao.IotDataRepository;
import com.zzm.haisi.dto.TeamCreationRequest;
import com.zzm.haisi.pojo.IotData;
import com.zzm.haisi.pojo.Team;
import com.zzm.haisi.service.TeamService;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.web.bind.annotation.*;

import java.util.List;

@RestController
public class  IotDataController {
    private final IotDataRepository iotDataRepository;
    @Autowired
    public IotDataController(IotDataRepository iotDataRepository) {
        this.iotDataRepository = iotDataRepository;
    }

    @GetMapping("/history")
    public List<IotData> getHistoryData() {
        return iotDataRepository.findAll();
    }
}
