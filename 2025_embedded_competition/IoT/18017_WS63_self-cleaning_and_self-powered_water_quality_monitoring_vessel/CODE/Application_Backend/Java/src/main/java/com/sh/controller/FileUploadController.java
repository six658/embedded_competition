package com.sh.controller;

import com.sh.pojo.Result;
import com.sh.utils.AliyunOssUtil;
import org.springframework.beans.factory.annotation.Autowired;

import org.springframework.web.bind.annotation.PostMapping;
import org.springframework.web.bind.annotation.RestController;
import org.springframework.web.multipart.MultipartFile;

import java.io.IOException;

@RestController
public class FileUploadController {
    @Autowired
    private AliyunOssUtil aliOssUtil;
    @PostMapping("/upload")
    public Result upload(MultipartFile file) throws IOException {
        String url=aliOssUtil.upload(file);
        return Result.success(url);
    }
}
