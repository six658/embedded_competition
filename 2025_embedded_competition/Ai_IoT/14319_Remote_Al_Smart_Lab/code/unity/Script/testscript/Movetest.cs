using System;
using System.Collections;
using System.Collections.Generic;
using UnityEngine;

public class Movetest : MonoBehaviour
{
    //测试 给PLayerdummy添加一个移动脚本
    public float speed = 5f;
    private CharacterController cc;
    public float moseSpeed ;
    private float xRotation = 0f;
    private Vector3 movement;
    private void Start()
    {
        cc = GetComponent<CharacterController>();
        //锁定鼠标
        Cursor.lockState = CursorLockMode.Locked;
        Cursor.visible = false;
    }

    private void Update()
    {
        //鼠标左右移动控制玩家旋转
        this.transform.Rotate(Vector3.up * (Input.GetAxis("Mouse X") * moseSpeed * Time.deltaTime));
        //鼠标上下移动控制屏幕上下移动
        xRotation -= Input.GetAxis("Mouse Y") * moseSpeed * Time.deltaTime;
        xRotation = Mathf.Clamp(xRotation, -89f, 89f);
        Camera.main.transform.localRotation = Quaternion.Euler(xRotation, 0f, 0f);
        //键盘控制移动
        float horizontal = Input.GetAxisRaw("Horizontal");
        float vertical = Input.GetAxisRaw("Vertical");
        Vector3 forward = this.transform.forward;
        Vector3 right = this.transform.right;
        forward.y = 0f; 
        right.y = 0f;
        movement = (forward.normalized * vertical + right.normalized * horizontal).normalized;
        cc.SimpleMove(movement * speed);
        //呼唤鼠标
        if (Input.GetKeyDown(KeyCode.Q))
        {
            Cursor.lockState = CursorLockMode.None;
            Cursor.visible = true;
        }
    }

    
}
    
