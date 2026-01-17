package com.axcbd.demo.repository;

import com.axcbd.demo.model.Humidity;
import org.springframework.data.jpa.repository.JpaRepository;
import org.springframework.data.jpa.repository.Query;

import java.util.List;
import java.util.Optional;

public interface HumidityRepository extends JpaRepository<Humidity,Integer> {

    @Query(value = "SELECT * FROM humidity ORDER BY created_at DESC LIMIT ?1", nativeQuery = true)
    List<Humidity> findTopNByCreatedAtDesc(int n);
}
