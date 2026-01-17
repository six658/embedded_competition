//此类用于管理所有的数据 

using UnityEngine;

public class GameDataMgr 
{
    //设置为单例模式
    private static GameDataMgr instance = new GameDataMgr();
    public static GameDataMgr Instance => instance;
    //鼠标灵敏度 默认100f
    public float mouseSensitivity;

    //初始化
    private GameDataMgr()
    {
        mouseSensitivity = PlayerPrefs.GetFloat("MouseSensitivity", 200f);
    }

    public void changemousestvy(float v)
    {
        mouseSensitivity = v;
        PlayerPrefs.SetFloat("MouseSensitivity", mouseSensitivity);
    }

}
