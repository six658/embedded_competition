package com.sh.pojo;

import lombok.Data;

import java.util.Date;
@Data
public class Boat {
    private Long id;
    private String ip;
    private Integer port;
    private String message;
    private Date createdAt;
}
