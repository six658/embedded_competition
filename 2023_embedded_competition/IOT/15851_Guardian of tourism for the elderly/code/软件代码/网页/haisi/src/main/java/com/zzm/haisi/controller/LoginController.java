package com.zzm.haisi.controller;

import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.GetMapping;

@Controller
public class LoginController {

    @GetMapping("/login")
    public String login() {
        return "login";
    }


    @GetMapping("/index")
    public String home() {
        return "index";
    }
    @GetMapping("/register")
    public String showRegistrationForm() {
        return "register";
    }
}

