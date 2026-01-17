package com.sh.pojo;

import lombok.Data;

@Data
public class UserPwd {
    private String old_pwd;
    private String new_pwd;
    private String re_pwd;
}
