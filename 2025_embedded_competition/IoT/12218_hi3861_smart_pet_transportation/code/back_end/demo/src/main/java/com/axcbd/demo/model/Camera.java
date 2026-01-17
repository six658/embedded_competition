package com.axcbd.demo.model;

import jakarta.persistence.*;
import lombok.Data;

@Data
@Entity
@Table(name = "cameras")
public class Camera {

    @Id
    @GeneratedValue(strategy = GenerationType.IDENTITY)
    @Column(name = "camera_id")
    private int cameraid;

    @Column(name = "user_id",nullable = false)
    private int userid;

    @Column(name = "rtsp_url",nullable = false)
    private String rtspurl;
}
