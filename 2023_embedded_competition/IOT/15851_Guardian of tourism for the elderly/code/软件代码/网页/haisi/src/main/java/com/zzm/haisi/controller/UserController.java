package com.zzm.haisi.controller;

import com.zzm.haisi.pojo.User;
import com.zzm.haisi.service.UserService;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.security.core.Authentication;
import org.springframework.security.core.context.SecurityContextHolder;
import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.PostMapping;
import org.springframework.web.bind.annotation.RequestBody;
import org.springframework.web.bind.annotation.RestController;

import java.util.HashMap;
import java.util.Map;


@RestController
public class UserController {

    @Autowired
    private UserService userService;

    @PostMapping("/registration")
    public User registerUserAccount(@RequestBody User user) throws Exception {
        System.out.println("========================================");
        return userService.registerNewUserAccount(user);
    }
    @GetMapping("/api/get_username")
    public Map<String, Object> getUsername() {
        Authentication authentication = SecurityContextHolder.getContext().getAuthentication();
        String currentUserName = authentication.getName();

        Map<String, Object> map = new HashMap<>();
        map.put("username", currentUserName);
        return map;
    }

}

