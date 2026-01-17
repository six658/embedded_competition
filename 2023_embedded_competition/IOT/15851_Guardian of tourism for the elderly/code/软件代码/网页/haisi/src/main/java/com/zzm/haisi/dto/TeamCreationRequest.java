package com.zzm.haisi.dto;

import com.zzm.haisi.pojo.Team;
import lombok.Data;

import java.util.List;

//@Data
public class TeamCreationRequest {
    private Team team;
    private List<String> members;

    public Team getTeam() {
        return team;
    }

    public void setTeam(Team team) {
        this.team = team;
    }

    public List<String> getMembers() {
        return members;
    }

    public void setMembers(List<String> members) {
        this.members = members;
    }
}
