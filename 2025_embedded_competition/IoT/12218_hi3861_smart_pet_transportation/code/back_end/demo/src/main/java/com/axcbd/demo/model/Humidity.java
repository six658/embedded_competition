package com.axcbd.demo.model;


import jakarta.persistence.*;
import lombok.Data;

import java.util.Date;

@Data
@Entity
@Table(name = "humidity")
public class Humidity {

    @Id
    @GeneratedValue(strategy = GenerationType.IDENTITY)
    @Column(name = "humidity_id")
    private int id;

    @Column(name = "value")
    private double value;

    @Temporal(TemporalType.TIMESTAMP) // 指定日期时间类型
    @Column(name = "created_at")
    private Date createdAt;
}
