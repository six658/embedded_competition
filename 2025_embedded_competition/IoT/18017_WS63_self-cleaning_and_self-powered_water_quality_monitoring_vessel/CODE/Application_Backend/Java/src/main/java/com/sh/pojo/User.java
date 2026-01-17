package com.sh.pojo;


import com.fasterxml.jackson.annotation.JsonIgnore;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.time.LocalDateTime;

@Data
@NoArgsConstructor
@AllArgsConstructor
public class User {
   // @NotNull
    private Integer id; // 主键ID

    private String username; // 用户名

    //@JsonIgnore // 忽略 password 字段序列化
    private String password; // 密码

   // @NotEmpty
    //@Pattern(regexp = "^\\S{1,10}$", message = "昵称长度必须在1到10个字符之间，且不能包含空白字符") // 正确使用 Pattern
    private String nickname; // 昵称

    //@NotEmpty
   // @Email
    private String email; // 邮箱

    private String userPic; // 用户头像地址

    private LocalDateTime createTime; // 创建时间

    private LocalDateTime updateTime; // 更新时间
}
