package com.sh.service;

import com.sh.pojo.User;

public interface UserService {
    //根据用户名查询用户
    User findByUserName(String username);

    //注册
    void register(String username, String password);

    boolean login(String username, String password);
//更新用户的信息
    void update(User user);

    void updateavtar(User user);

    void updatePwd(Integer id, String newPwd);
}
