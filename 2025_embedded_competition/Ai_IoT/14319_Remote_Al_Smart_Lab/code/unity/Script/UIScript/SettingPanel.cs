using System.Collections;
using System.Collections.Generic;
using UnityEngine;
using UnityEngine.UI;

public class SettingPanel : BasePanel
{
    public Button exit;
    public Slider mouseSensitivity;
    private raycheckscript raycheck;
    public override void Init()
    {
        GameObject ray = GameObject.Find("raycheck");
        raycheck = ray.GetComponent<raycheckscript>();
        UpdatePanel();
        exit.onClick.AddListener(() =>
        {
            UIManager.Instance.ShowPanel<MyPlayerPanel>();
            UIManager.Instance.HidePanel<SettingPanel>();
            //如果不在观察
            if (!raycheck.islook)
            {
                //恢复移动 
                PlayerScript.Instace.moveable = true;
                PlayerScript.Instace.cameramover = true;
                //锁定鼠标
                Cursor.lockState = CursorLockMode.Locked;
                Cursor.visible = false;
            }
            Collider _collider = ray.GetComponent<Collider>();
            _collider.enabled = true;
        });
        //管理鼠标灵敏度的slider
        mouseSensitivity.onValueChanged.AddListener((v) =>
        {
            GameDataMgr.Instance.changemousestvy(v);
        });
    }

    public void UpdatePanel()
    {
        mouseSensitivity.value = GameDataMgr.Instance.mouseSensitivity;
    }
}
