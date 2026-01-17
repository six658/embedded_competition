using System;
using System.Collections;
using System.Collections.Generic;
using UnityEngine;

public class PlayerScript: MonoBehaviour
{
    private static PlayerScript instance;
    public static PlayerScript Instace { get => instance; }

    [Header("Settings")]
    //我们使用角色控制器重构一下PlayerScript
    private CharacterController cc;
    public Transform playerBody; // 玩家Transform
    public Transform playerCamera; // 摄像机Transform
    
    public bool moveable = false;
    public bool cameramover = false;

    public float speed = 5; //玩家移速

    private float xRotation = 0f;

    
    
    public raycheckscript raycheck;
    [Header("Jump Settings")]
    public float jumpHeight = 1.0f;    // 跳跃高度
    public float gravity = -9.81f;     // 重力加速度
    private float verticalVelocity;    // 垂直方向速度
    private bool isJumping;            // 跳跃状态
    public float groundCheckDistance = 0.2f; // 地面检测距离
    
    
    

    void Start()
    {
        
        instance = this;
        //鼠标锁定
        Cursor.lockState = CursorLockMode.Locked;
        Cursor.visible = false;
        cc = GetComponent<CharacterController>();
        
        
    }

    private void OnCollisionEnter(Collision other)
    {
        if (other.gameObject.CompareTag("Ground"))
        {
            // moveable = true;
            
        }
    }

    void Update()
    {
        //跳跃功能实现
        bool isGrounded = cc.isGrounded;
    
        // 重置跳跃状态
        if (isGrounded && verticalVelocity < 0)
        {
            verticalVelocity = -2f; // 轻微下压力确保贴地
            isJumping = false;
        }

        // 跳跃输入检测
        if (Input.GetKeyDown(KeyCode.Space) && isGrounded)
        {
            // 计算跳跃初速度（v = sqrt(2gh)）
            verticalVelocity = Mathf.Sqrt(jumpHeight * -2f * gravity);
            isJumping = true;
        }

        // 应用重力
        verticalVelocity += gravity * Time.deltaTime;

        
       
       

        if (cameramover)
        {
            float mouseX = Input.GetAxis("Mouse X") * GameDataMgr.Instance.mouseSensitivity * Time.deltaTime;
            float mouseY = Input.GetAxis("Mouse Y") * GameDataMgr.Instance.mouseSensitivity * Time.deltaTime;

            // 插值
            xRotation -= mouseY;
            xRotation = Mathf.Clamp(xRotation, -89f, 89f); 

            // 转动相机
            playerCamera.localRotation = Quaternion.Euler(xRotation, 0f, 0f);

            // 玩家转动
            playerBody.Rotate(Vector3.up * mouseX);
        }

        if (moveable)
        {
            // 玩家移动
            float horizontal = Input.GetAxisRaw("Horizontal");
            float vertical = Input.GetAxisRaw("Vertical");

            
            Vector3 forward = playerCamera.forward;
            Vector3 right = playerCamera.right;
            forward.y = 0f; 
            right.y = 0f;
            
            Vector3 movement = (forward.normalized * vertical + right.normalized * horizontal).normalized;
            Vector3 move = movement * speed * Time.deltaTime;

            // 合并垂直速度
            move.y = verticalVelocity * Time.deltaTime;

            cc.Move(move);
        }
        
        //监听键盘输入
        //打开设置
        if (Input.GetKeyDown(KeyCode.Q)&& !raycheckscript.Instance.islook)
        {
            //禁止移动 且 失活raycheck
            moveable = cameramover = false;
            GameObject ray = GameObject.Find("raycheck");
            ray.GetComponent<Collider>().enabled = false;
            //解锁鼠标
            Cursor.lockState = CursorLockMode.None;
            Cursor.visible = true;
            UIManager.Instance.ShowPanel<SettingPanel>();
            UIManager.Instance.HidePanel<MyPlayerPanel>();

            
        }
    }
   
   
}
