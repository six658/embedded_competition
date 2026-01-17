package com.zzm.haisi.dao;

import com.zzm.haisi.pojo.IotData;
import org.springframework.data.jpa.repository.JpaRepository;
import org.springframework.data.jpa.repository.Query;

public interface IotDataRepository extends JpaRepository<IotData, Long> {

    @Query(value = "SELECT i FROM IotData i WHERE i.id = (SELECT MAX(id) FROM IotData)")
    IotData findLatestRecord();
}

