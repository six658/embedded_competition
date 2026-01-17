# 基于海思星闪WS63EV100的小麦智能育苗系统与多模态AI决策引擎

## 作品简介
```
该平台利用基于海思WS63星闪开发板集成多类型传感器，土壤传感器精准捕获土壤状态，环境传感器实时监测温湿度、光强、CO₂浓度等参数，并通过对环境控制元件的实现对小麦胶囊式胁迫舱干旱胁迫实验环境的精准调控。并通过星闪集成控制，进行1V8多台胁迫仓集成实验场景设置，一键设置对照实验和空白实验。
```

## 目录结构
```
CODE
├── SLE_XIAOMAI_CLIENT  客户端代码
│   ├── inc
│   │   ├── bh1750.h
│   │   ├── SLE_XIAOMAI_Client.h
│   │   ├── soil_moisture.h
|   └── src
|   |   ├── bh1750.c
|   |   ├── ligsoil.c
|   |   ├── SLE_SLE_XIAOMAI_Client.c
|   |   ├── soil_moisture.c
└── SLE_XIAOMAI_Server  服务端代码
│   ├── inc
│   │   ├── SLE_XIAOMAI_Server_adv.h
│   │   ├── SLE_XIAOMAI_Server.h
│   └── src
│   |   ├── SLE_XIAOMAI_Server_adv.c
│   |   ├── SLE_XIAOMAI_Server.c
└── README.md  项目详细介绍



```

## 代码介绍

