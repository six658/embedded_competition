package com.zzm.haisi.service;

import com.zzm.haisi.dao.TeamMemberRepository;
import com.zzm.haisi.dao.TeamRepository;
import com.zzm.haisi.pojo.Team;
import com.zzm.haisi.pojo.TeamMember;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Service;
import org.springframework.transaction.annotation.Transactional;

import java.util.List;
import java.util.Optional;

@Service
public class TeamService {

    private final TeamRepository teamRepository;
    private final TeamMemberRepository teamMemberRepository;

    @Autowired
    public TeamService(TeamRepository teamRepository, TeamMemberRepository teamMemberRepository) {
        this.teamRepository = teamRepository;
        this.teamMemberRepository = teamMemberRepository;
    }

    @Transactional
    public Team createTeam(Team team, List<String> memberNames) {
        // Save the team
        Team savedTeam = teamRepository.save(team);

        // Save each member
        for (String memberName : memberNames) {
            TeamMember member = new TeamMember();
            member.setMemberName(memberName);
            member.setTeam(team);
            teamMemberRepository.save(member);
        }

        return savedTeam;
    }
    public Team getTeam(int id) {
        // 这里假设你有一个 TeamRepository
        Optional<Team> teamOptional = teamRepository.findById(id);
        if(teamOptional.isPresent()){
            return teamOptional.get();
        } else {
            throw new RuntimeException("Team not found for id :: " + id);
        }
    }

    public List<Team> getAllTeams() {
        return teamRepository.findAll();
    }

    @Transactional
    public Team updateTeam(int id, Team newTeamData, List<String> memberNames) {
        Optional<Team> optionalTeam = teamRepository.findById(id);
        if (!optionalTeam.isPresent()) {
            // Handle the case where the team with the given ID doesn't exist
            // You could throw an exception here, or return null, depending on your requirements
            return null;
        }

        Team team = optionalTeam.get();

        // Update the team data
        team.setTeamName(newTeamData.getTeamName());
        team.setGuideName(newTeamData.getGuideName());
        team.setGuidePhone(newTeamData.getGuidePhone());
        team.setClimbingAddress(newTeamData.getClimbingAddress());
        teamRepository.save(team);

        // Remove the old members
        team.getMembers().clear();
        teamMemberRepository.deleteByTeam(team);

        // Add the new members
        for (String memberName : memberNames) {
            TeamMember member = new TeamMember();
            member.setMemberName(memberName);
            member.setTeam(team);
            teamMemberRepository.save(member);
        }

        return team;
    }

    @Transactional
    public void deleteTeam(int id) {
        Optional<Team> optionalTeam = teamRepository.findById(id);
        if (!optionalTeam.isPresent()) {
            // Handle the case where the team with the given ID doesn't exist
            // You could throw an exception here, or do nothing, depending on your requirements
            return;
        }

        Team team = optionalTeam.get();

        // Remove the team members
        team.getMembers().clear();
        teamMemberRepository.deleteByTeam(team);

        // Delete the team
        teamRepository.delete(team);
    }
}
