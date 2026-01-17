package com.zzm.haisi.dao;

import com.zzm.haisi.pojo.Team;
import com.zzm.haisi.pojo.TeamMember;
import org.springframework.data.jpa.repository.JpaRepository;


    public interface TeamMemberRepository extends JpaRepository<TeamMember, Long> {
        void deleteByTeam(Team team);
    }


