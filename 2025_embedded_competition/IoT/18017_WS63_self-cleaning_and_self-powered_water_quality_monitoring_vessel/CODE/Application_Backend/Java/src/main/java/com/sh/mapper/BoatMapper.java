package com.sh.mapper;

import com.sh.pojo.Boat;
import org.apache.ibatis.annotations.Mapper;
import org.apache.ibatis.annotations.Select;

@Mapper
public interface BoatMapper {
    void update(Boat boat);
    @Select("select * from boat where id=1")
    Boat getBoat();
}
