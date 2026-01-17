import { createRouter, createWebHashHistory } from "vue-router";
const router = createRouter({
    history: createWebHashHistory(),
    routes: [
        {
            path: "/login",
            component: import("../views/login.vue"),
            name: "login",
        },
        {
            path: "/home",
            component: import("../views/home.vue"),
            name: "home",
            children: [
                {
                    path: "UserInfo",
                    component: import("../components/controller/UserInfo.vue"),
                },
                {
                    path: "DeviceManager",
                    component: import("../components/controller/DeviceManager.vue"),
                },
                {
                    path: "PortableDeviceManager",
                    component: import("../components/controller/PortableDeviceManager.vue"),
                },
                {
                    path: "WarnConfig",
                    component: import("../components/controller/WarnConfig.vue"),
                },
                // {
                //     path:"DeviceData",
                //     component:import("@/components/data/DeviceData.vue"),
                // },
                {
                    path: "DeviceData",
                    component: () => import("@/components/data/DeviceData.vue"),
                    name: "DeviceData",
                },
                {
                    path: "PortableDeviceData",
                    component: import("@/components/data/PortableDeviceData.vue"),
                },
                {
                    path: "WarningData",
                    component: import("@/components/data/WarningData.vue"),
                }, {
                    path: "FileData",
                    component: import("@/components/tables/FileDataTable.vue"),
                }
            ]
        },
        {
            path: "/404",
            component: import("../views/404.vue"),
            name: "404",
        }

    ]
})

export default router