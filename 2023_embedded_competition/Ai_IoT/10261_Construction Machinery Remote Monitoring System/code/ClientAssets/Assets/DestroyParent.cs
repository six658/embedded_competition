using UnityEngine;
using UnityEngine.UI;
public class DestroyParent : MonoBehaviour
{

    private Button button; // 存储按钮组件引用


    void Start()
    {
        // 获取与此脚本关联的按钮组件
        button = GetComponent<Button>();

        // 添加按钮点击事件回调函数
        button.onClick.AddListener(OnClick);
    }

    void OnClick()
    {

        Destroy(transform.parent.gameObject);
    }
}