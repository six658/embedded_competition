package com.zzm.haisi.controller;

import com.zzm.haisi.dto.TeamCreationRequest;
import com.zzm.haisi.pojo.Team;
import com.zzm.haisi.service.TeamService;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.web.bind.annotation.*;

import java.util.List;

@RestController
@RequestMapping("/teams")
public class TeamController {

    private final TeamService teamService;

    @Autowired
    public TeamController(TeamService teamService) {
        this.teamService = teamService;
    }

    @PostMapping
    public Team createTeam(@RequestBody TeamCreationRequest request) {
        return teamService.createTeam(request.getTeam(), request.getMembers());
    }
    @GetMapping
    public List<Team> getAllTeams() {
        return teamService.getAllTeams();
    }
    @GetMapping("/{id}")
    public Team getTeam(@PathVariable int id) {
        // 这里假设你的 TeamService 有一个 getTeam 方法
        return teamService.getTeam(id);
    }

    @PutMapping("/{id}")
    public Team updateTeam(@PathVariable int id, @RequestBody TeamCreationRequest request) {
        // 这里假设你的 TeamService 有一个 updateTeam 方法
        return teamService.updateTeam(id, request.getTeam(), request.getMembers());
    }

    @DeleteMapping("/{id}")
    public void deleteTeam(@PathVariable int id) {
        // 这里假设你的 TeamService 有一个 deleteTeam 方法
        teamService.deleteTeam(id);
    }
}