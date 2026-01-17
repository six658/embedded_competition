package com.axcbd.demo.model;


import jakarta.persistence.*;
import lombok.Data;

import java.util.Date;

@Data
@Entity
@Table(name = "camera_information")
public class CameraInformation {
    @Id
    @GeneratedValue(strategy = GenerationType.IDENTITY)
    @Column(name = "information_id")
    private int informationid;

    @Column(name = "camera_id")
    private int cameraid;

    @Temporal(TemporalType.TIMESTAMP)
    @Column(name = "created_at")
    private Date createdat;

    @Column(name = "image_url")
    private String imageurl;

    @Column(name = "information")
    private String information;
}
