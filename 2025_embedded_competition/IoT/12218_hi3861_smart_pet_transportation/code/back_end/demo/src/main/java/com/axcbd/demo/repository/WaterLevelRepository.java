package com.axcbd.demo.repository;

import com.axcbd.demo.model.Humidity;
import com.axcbd.demo.model.Temperature;
import com.axcbd.demo.model.WaterLevel;
import org.springframework.data.jpa.repository.JpaRepository;
import org.springframework.data.jpa.repository.Query;

import java.util.List;

public interface WaterLevelRepository extends JpaRepository<WaterLevel,Integer> {

    @Query(value = "SELECT * FROM waterlevel ORDER BY created_at DESC LIMIT ?1", nativeQuery = true)
    List<WaterLevel> findTopNByCreatedAtDesc(int n);
}
