package com.sh.pojo;


import lombok.Data;


@Data
public class ArticlePageDto {

    private Integer pageNum;
    private Integer pageSize;

    private Integer categoryId;
    private String state;
    private Integer createUser;
}
