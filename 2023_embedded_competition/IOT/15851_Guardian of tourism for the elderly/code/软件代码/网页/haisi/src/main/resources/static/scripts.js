var teamList = [
    {
        teamName: '海思智行二队',
        guideName: '导游: 吕富源'
    },
    {
        teamName: '海思智行一队',
        guideName: '导游: 张三'
    }

];

// 全局变量
var currentAction = 'add'; // 'add' 或 'edit'
var currentTeamId = null; // 正在修改的队伍的id

function loadTeams() {
    $.ajax({
        type: 'GET',
        url: '/teams',  // 这个URL需要替换成你的API地址
        success: function(data) {
            // 清空当前的队伍列表
            $('#team-info-content table tbody').empty();

            // 使用新的数据生成新的队伍列表
            for (var i = 0; i < data.length; i++) {
                var tr = $('<tr>');

                // 获取所有成员的名称
                var membersString = '';
                if(data[i].members){
                    var memberNames = data[i].members.map(function(member) {
                        return member.memberName;
                    });
                    // 将所有成员的名称组合成一个字符串，成员之间用逗号分隔
                    membersString = memberNames.join(', ');
                }

                tr.append('<td>' + data[i].teamName + '</td>');
                tr.append('<td>' + data[i].guideName + '</td>');
                tr.append('<td>' + data[i].guidePhone + '</td>');
                tr.append('<td>' + data[i].climbingAddress + '</td>');
                tr.append('<td>' + membersString + '</td>');  // 显示所有成员的名称
                tr.append('<td>' + (data[i].members.length+1) + '</td>');
                tr.append('<td><button class="table-button edit">修改</button><button class="table-button delete">删除</button></td>');
                tr.attr('data-id', data[i].id);  // 给行添加"data-id"属性

                $('#team-info-content table tbody').append(tr);
            }
        },
        error: function(jqXHR, textStatus, errorThrown) {
            console.error('Error: ' + textStatus, errorThrown);
        }
    });
}

function clearModal() {
    // 清空模态框中的输入字段
    $('#team-name-input').val('');
    $('#guide-name-input').val('');
    $('#guide-phone-input').val('');
    $('#climbing-address-input').val('');
    $('.member-name-input').remove();
    $('#members-input-group').append('<div class="form-group"><input type="text" class="form-control member-name-input" placeholder="队员名字" required></div>');
}

function fillModalWithCurrentTeamInfo() {
    console.log("修改启动get");
    // 从服务器获取当前队伍的信息，并填充到模态框中
    $.ajax({
        type: 'GET',
        url: '/teams/' + currentTeamId,
        success: function(data) {
            console.log(data)
            $('#team-name-input').val(data.teamName);
            $('#guide-name-input').val(data.guideName);
            $('#guide-phone-input').val(data.guidePhone);
            $('#climbing-address-input').val(data.climbingAddress);
            $('.member-name-input').remove();
            for (var i = 0; i < data.members.length; i++) {
                $('#members-input-group').append('<div class="form-group"><input type="text" class="form-control member-name-input" value="' + data.members[i].memberName + '" required></div>');
            }
        },
        error: function(jqXHR, textStatus, errorThrown) {
            console.error('Error: ' + textStatus, errorThrown);
        }
    });
}

$(document).ready(function() {

    $('body').on('click', '.add', function() {
        currentAction = 'add';
        clearModal();
    });

    $('body').on('click', '.edit', function() {
        console.log("Edit button clicked");
        currentAction = 'edit';
        currentTeamId = $(this).closest('tr').attr('data-id');  // 从当前行的"data-id"属性获取队伍的id
        console.log("Current team id: ", currentTeamId);
        fillModalWithCurrentTeamInfo();
        $('#addTeamModal').modal('show');

    });
    $('body').on('click', '.delete', function() {
        var teamId = $(this).closest('tr').attr('data-id');  // 从当前行的"data-id"属性获取队伍的id

        $.ajax({
            type: 'DELETE',
            url: '/teams/' + teamId,
            success: function(data) {
                loadTeams();
            },
            error: function(jqXHR, textStatus, errorThrown) {
                console.error('Error: ' + textStatus, errorThrown);
            }
        });
    });

    $('#save-team').on('click', function() {
        var members = [];
        $('.member-name-input').each(function() {
            members.push($(this).val());
        });

        var data = {
            team: {
                teamName: $('#team-name-input').val(),
                guideName: $('#guide-name-input').val(),
                guidePhone: $('#guide-phone-input').val(),
                climbingAddress: $('#climbing-address-input').val()
            },
            members: members
        };

        var type = currentAction === 'add' ? 'POST' : 'PUT';
        var url = currentAction === 'add' ? '/teams' : '/teams/' + currentTeamId;

        $.ajax({
            type: type,
            url: url,
            data: JSON.stringify(data),
            contentType: 'application/json',
            success: function(data) {
                $('#addTeamModal').modal('hide');
                loadTeams();
            },
            error: function(jqXHR, textStatus, errorThrown) {
                console.error('Error: ' + textStatus, errorThrown);
            }
        });
    });

    $('#add-member').on('click', function() {
        $('#members-input-group').append('<div class="form-group"><input type="text" class="form-control member-name-input" placeholder="队员名字" required></div>');
    });

    loadTeams();
});

var myHeartChart;
var myOxygenChart;
var myChart;
var userData={};
let heartbeatData = [];
let heartbeatData2 = [];
let heartbeatData3 = [];
var myHeartChart2;
var myOxygenChart2;
var myHeartChart3;
var myOxygenChart3;
var myHeartOption = {
    title: {
        left: 'center',
        text: 'Heartbeat Data - Current: N/A' // 初始标题文本
    },
    tooltip: {
        trigger: 'axis'
    },
    xAxis: {
        type: 'time',
        splitLine: {
            show: false
        },
        axisLabel: {
            // interval: function(index, value) {
            //     // 每30秒显示一次标签
            //     var date = new Date(value);
            //     return date.getSeconds() % 30 === 0;
            // },
            formatter: function (value, index) {
                // 使用 echarts 提供的时间格式化函数
                var date = echarts.format.formatTime('hh:mm', value);
                return date;
            }
        },
    },

    yAxis: {
        type: 'value',
        splitLine: {
            show: false
        },
        markLine: {
            data: [],
            label: {
                show: true,
                formatter: '当前心率: {c}',
                position: 'middle'
            }
        },
    },
    series: [
        {
            name: 'Heartbeat',
            type: 'line',
            smooth: true,
            itemStyle: {
                color: '#FF0000' // 红色线条
            },
            areaStyle: { // 红色的线条下方阴影
                color: new echarts.graphic.LinearGradient(0, 0, 0, 1, [
                    {
                        offset: 0,
                        color: 'rgba(255,0,0,0.8)' // 深红色
                    },
                    {
                        offset: 1,
                        color: 'rgba(255,0,0,0.3)' // 浅红色
                    }
                ])
            },
            data: heartbeatData
        }
    ]

};
var oxygenOption = {
    tooltip: {
        trigger: 'item'
    },
    legend: {
        top: '5%',
        left: 'center'
    },
    series: [
        {
            name: 'Blood Oxygen',
            type: 'pie',
            radius: ['20%', '50%'],
            avoidLabelOverlap: false,
            itemStyle: {
                borderRadius: 10,
                borderColor: '#fff',
                borderWidth: 2
            },
            label: {
                show: true,
                position: 'center',
                formatter: () => '血氧溶度：' + "{oxygen}%",  // 用函数返回的方式来更改文本
                fontSize: 40,  // 增大字体大小
                fontWeight: 'bold',
                color: '#000'
            },
            emphasis: {
                label: {
                    show: true,
                    fontSize: 50,  // 鼠标悬停时，增大字体大小
                    fontWeight: 'bold',
                    formatter: () => '血氧溶度：' + "{oxygen}%",   // 鼠标悬停时的文本
                }
            },
            labelLine: {
                show: false
            },
            data: []
        }
    ]
};
// var myHeartOption2 = {
//     title: {
//         left: 'center',
//         text: 'Heartbeat Data - Current: N/A' // 初始标题文本
//     },
//     tooltip: {
//         trigger: 'axis'
//     },
//     xAxis: {
//         type: 'time',
//         splitLine: {
//             show: false
//         },
//         axisLabel: {
//             formatter: function (value, index) {
//                 // 使用 echarts 提供的时间格式化函数
//                 var date = echarts.format.formatTime('hh:mm:ss', value);
//                 return date;
//             }
//         },
//     },
//
//     yAxis: {
//         type: 'value',
//         splitLine: {
//             show: false
//         },
//         markLine: {
//             data: [],
//             label: {
//                 show: true,
//                 formatter: '当前心率: {c}',
//                 position: 'middle'
//             }
//         },
//     },
//     series: [
//         {
//             name: 'Heartbeat',
//             type: 'line',
//             smooth: true,
//             itemStyle: {
//                 color: '#FF0000' // 红色线条
//             },
//             areaStyle: { // 红色的线条下方阴影
//                 color: new echarts.graphic.LinearGradient(0, 0, 0, 1, [
//                     {
//                         offset: 0,
//                         color: 'rgba(255,0,0,0.8)' // 深红色
//                     },
//                     {
//                         offset: 1,
//                         color: 'rgba(255,0,0,0.3)' // 浅红色
//                     }
//                 ])
//             },
//             data: heartbeatData
//         }
//     ]
//
// };
// var oxygenOption2 = {
//     tooltip: {
//         trigger: 'item'
//     },
//     legend: {
//         top: '5%',
//         left: 'center'
//     },
//     series: [
//         {
//             name: 'Blood Oxygen',
//             type: 'pie',
//             radius: ['20%', '50%'],
//             avoidLabelOverlap: false,
//             itemStyle: {
//                 borderRadius: 10,
//                 borderColor: '#fff',
//                 borderWidth: 2
//             },
//             label: {
//                 show: true,
//                 position: 'center',
//                 formatter: () => '血氧溶度：' + "{oxygen}%",  // 用函数返回的方式来更改文本
//                 fontSize: 40,  // 增大字体大小
//                 fontWeight: 'bold',
//                 color: '#000'
//             },
//             emphasis: {
//                 label: {
//                     show: true,
//                     fontSize: 50,  // 鼠标悬停时，增大字体大小
//                     fontWeight: 'bold',
//                     formatter: () => '血氧溶度：' + "{oxygen}%",   // 鼠标悬停时的文本
//                 }
//             },
//             labelLine: {
//                 show: false
//             },
//             data: []
//         }
//     ]
// };
//
// var myHeartOption3 = {
//     title: {
//         left: 'center',
//         text: 'Heartbeat Data - Current: N/A' // 初始标题文本
//     },
//     tooltip: {
//         trigger: 'axis'
//     },
//     xAxis: {
//         type: 'time',
//         splitLine: {
//             show: false
//         },
//         axisLabel: {
//             formatter: function (value, index) {
//                 // 使用 echarts 提供的时间格式化函数
//                 var date = echarts.format.formatTime('hh:mm', value);
//                 return date;
//             }
//         },
//     },
//
//     yAxis: {
//         type: 'value',
//         splitLine: {
//             show: false
//         },
//         markLine: {
//             data: [],
//             label: {
//                 show: true,
//                 formatter: '当前心率: {c}',
//                 position: 'middle'
//             }
//         },
//     },
//     series: [
//         {
//             name: 'Heartbeat',
//             type: 'line',
//             smooth: true,
//             itemStyle: {
//                 color: '#FF0000' // 红色线条
//             },
//             areaStyle: { // 红色的线条下方阴影
//                 color: new echarts.graphic.LinearGradient(0, 0, 0, 1, [
//                     {
//                         offset: 0,
//                         color: 'rgba(255,0,0,0.8)' // 深红色
//                     },
//                     {
//                         offset: 1,
//                         color: 'rgba(255,0,0,0.3)' // 浅红色
//                     }
//                 ])
//             },
//             data: heartbeatData
//         }
//     ]
//
// };
// var oxygenOption3 = {
//     tooltip: {
//         trigger: 'item'
//     },
//     legend: {
//         top: '5%',
//         left: 'center'
//     },
//     series: [
//         {
//             name: 'Blood Oxygen',
//             type: 'pie',
//             radius: ['20%', '50%'],
//             avoidLabelOverlap: false,
//             itemStyle: {
//                 borderRadius: 10,
//                 borderColor: '#fff',
//                 borderWidth: 2
//             },
//             label: {
//                 show: true,
//                 position: 'center',
//                 formatter: () => '血氧溶度：' + "{oxygen}%",  // 用函数返回的方式来更改文本
//                 fontSize: 40,  // 增大字体大小
//                 fontWeight: 'bold',
//                 color: '#000'
//             },
//             emphasis: {
//                 label: {
//                     show: true,
//                     fontSize: 50,  // 鼠标悬停时，增大字体大小
//                     fontWeight: 'bold',
//                     formatter: () => '血氧溶度：' + "{oxygen}%",   // 鼠标悬停时的文本
//                 }
//             },
//             labelLine: {
//                 show: false
//             },
//             data: []
//         }
//     ]
// };

var option = {
    xAxis: {
        type: 'category',
        data: ['导游海拔', '苏晓格海拔', '郑梓铭海拔']
    },
    yAxis: {
        type: 'value',
        max: 'dataMax'
    },
    series: [
        {
            type: 'bar',
            data: [
                {value: 0, itemStyle: {color: 'red'}},
                {value: 0, itemStyle: {color: 'blue'}},
                {value: 0, itemStyle: {color: 'purple'}}
            ],
            label: {
                show: true,
                position: 'top',
                valueAnimation: true
            }
        }
    ],
    animationDuration: 3000,
    animationDurationUpdate: 3000,
    animationEasing: 'linear',
    animationEasingUpdate: 'linear'
};

function updateOxygen3(oxygen) {
    if(oxygen!=255) {
        let pieData = [
            {value: oxygen, name: 'Oxygen', itemStyle: {color: 'red'}},
            {value: 100 - oxygen, name: 'Non-Oxygen', itemStyle: {color: 'purple'}}
        ];

        myOxygenChart3.setOption({
            series: [{
                data: pieData,
                label: {
                    show: true,
                    formatter: () => `血氧溶度：${oxygen}%`,
                    fontSize: 40,
                    fontWeight: 'bold',
                    color: '#000'
                },
                emphasis: {
                    label: {
                        formatter: () => `血氧溶度：${oxygen}%`,  // 鼠标悬停时的文本
                    }
                },
            }]
        });
    }
}
function updateHeart3(heartbeat){
    // 当收到新的心跳数据时，添加到heartbeatData数组中
    if(heartbeat!=255) {
        var timestamp = new Date().toISOString(); // 使用当前时间作为时间戳

        // 如果是第一条心跳数据，添加一个初始值
        if (heartbeatData3.length === 0) {
            var initialTimestamp = new Date();
            initialTimestamp.setSeconds(initialTimestamp.getSeconds() - 1); // 回溯一秒
            heartbeatData3.push([initialTimestamp.toISOString(), 0]); // 初始值为0
        }

        heartbeatData3.push([timestamp, heartbeat]);
        console.log("Heartbeat data: ", heartbeatData3); //添加一个console.log来检查heartbeatData是否更新成功

        // 如果数据过多，可以移除旧的数据
        if (heartbeatData3.length > 1000) {
            heartbeatData3.shift();
        }

        // 使用新的心跳数据更新图表
        myHeartChart3.setOption({
            series: [{
                data: heartbeatData3,
                markLine: {
                    data: [
                        {yAxis: heartbeat}
                    ]
                },

            }],
            title: {
                text: `当前心率值: ${heartbeat}` // 更新标题文本
            }
        });
    }
}
function updateOxygen(oxygen) {
    if(oxygen!=255) {
    let pieData = [
        { value: oxygen, name: 'Oxygen', itemStyle: { color: 'red' } },
        { value: 100-oxygen, name: 'Non-Oxygen', itemStyle: { color: 'purple' } }
    ];

        myOxygenChart.setOption({
            series: [{
                data: pieData,
                label: {
                    show: true,
                    formatter: () => `血氧溶度：${oxygen}%`,
                    fontSize: 40,
                    fontWeight: 'bold',
                    color: '#000'
                },
                emphasis: {
                    label: {
                        formatter: () => `血氧溶度：${oxygen}%`,  // 鼠标悬停时的文本
                    }
                },
            }]
        });
    }
}
function updateHeart(heartbeat){
    console.log('=============================================================================================================')
    console.log(heartbeat)
    // 当收到新的心跳数据时，添加到heartbeatData数组中
    var timestamp = new Date().toISOString(); // 使用当前时间作为时间戳

    // 如果是第一条心跳数据，添加一个初始值
    if(heartbeat!=255) {

        if (heartbeatData.length === 0) {
            var initialTimestamp = new Date();
            initialTimestamp.setSeconds(initialTimestamp.getSeconds() - 1); // 回溯一秒
            heartbeatData.push([initialTimestamp.toISOString(), 0]); // 初始值为0

        }
            heartbeatData.push([timestamp, heartbeat]);
            console.log("Heartbeat data: ", heartbeatData); //添加一个console.log来检查heartbeatData是否更新成功

            // 如果数据过多，可以移除旧的数据
            if (heartbeatData.length > 1000) {
                heartbeatData.shift();
            }

            // 使用新的心跳数据更新图表
            myHeartChart.setOption({
                series: [{
                    data: heartbeatData,
                    markLine: {
                        data: [
                            {yAxis: heartbeat}
                        ]
                    },

                }],
                title: {
                    text: `当前心率值: ${heartbeat}` // 更新标题文本
                }
            });

    }
}
function updateOxygen2(oxygen) {
    if ( oxygen!=255) {
        let pieData = [
            {value: oxygen, name: 'Oxygen', itemStyle: {color: 'red'}},
            {value: 100 - oxygen, name: 'Non-Oxygen', itemStyle: {color: 'purple'}}
        ];

        myOxygenChart2.setOption({
            series: [{
                data: pieData,
                label: {
                    show: true,
                    formatter: () => `血氧溶度：${oxygen}%`,
                    fontSize: 40,
                    fontWeight: 'bold',
                    color: '#000'
                },
                emphasis: {
                    label: {
                        formatter: () => `血氧溶度：${oxygen}%`,  // 鼠标悬停时的文本
                    }
                },
            }]
        });
    }
}
function updateHeart2(heartbeat){
    // 当收到新的心跳数据时，添加到heartbeatData数组中
    var timestamp = new Date().toISOString(); // 使用当前时间作为时间戳
   if(heartbeat!=255) {
       // 如果是第一条心跳数据，添加一个初始值
       if (heartbeatData2.length === 0) {
           var initialTimestamp = new Date();
           initialTimestamp.setSeconds(initialTimestamp.getSeconds() - 1); // 回溯一秒
           heartbeatData2.push([initialTimestamp.toISOString(), 0]); // 初始值为0
       }

       heartbeatData2.push([timestamp, heartbeat]);
       console.log("Heartbeat2 data: ", heartbeatData2); //添加一个console.log来检查heartbeatData是否更新成功

       // 如果数据过多，可以移除旧的数据
       if (heartbeatData2.length > 1000) {
           heartbeatData2.shift();
       }

       // 使用新的心跳数据更新图表
       myHeartChart2.setOption({
           series: [{
               data: heartbeatData2,
               markLine: {
                   data: [
                       {yAxis: heartbeat}
                   ]
               },

           }],
           title: {
               text: `当前心率值: ${heartbeat}` // 更新标题文本
           }
       });
   }
}
function initGpsAndMap(gpsDataDiv, mapDiv, barChartDiv, oxygenChartDiv,heartBeatChartDiv,oxygenChartDiv2,heartBeatChartDiv2,heartBeatChartDiv3,oxygenChartDiv3) {
    // var gpsDataDiv = document.getElementById('gpsData');
    // var mapDiv = document.getElementById('allmap');
    myHeartChart = echarts.init(heartBeatChartDiv);
    myChart = echarts.init(barChartDiv);
    myOxygenChart = echarts.init(oxygenChartDiv);
    myHeartChart2 = echarts.init(heartBeatChartDiv2);
    myOxygenChart2 = echarts.init(oxygenChartDiv2);
    myHeartChart3 = echarts.init(heartBeatChartDiv3);
    myOxygenChart3 = echarts.init(oxygenChartDiv3);
    myOxygenChart.setOption(oxygenOption);
    myHeartChart.setOption(myHeartOption);
    myOxygenChart2.setOption(oxygenOption);
    myHeartChart2.setOption(myHeartOption);
    myOxygenChart3.setOption(oxygenOption);
    myHeartChart3.setOption(myHeartOption);
    var socket = new SockJS('http://localhost:8080/ws');
    var stompClient = Stomp.over(socket);
    var points = []; // 用于存储接收到的所有GPS点
    var polyline; // 不要在这里初始化polyline
    var points2 = []; // 用于存储接收到的所有GPS点
    var points3 = []; // 用于存储接收到的所有GPS点
    var polyline2;
    var polyline3;
    var marker;
    var marker2;
    var marker3;
    var redIcon = new BMapGL.Icon("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='30' height='30'%3E%3Cpolygon points='15,0 30,30 0,30' fill='red' /%3E%3C/svg%3E", new BMapGL.Size(15, 15));
    var blueIcon = new BMapGL.Icon("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='30' height='30'%3E%3Cpolygon points='15,0 30,30 0,30' fill='blue' /%3E%3C/svg%3E", new BMapGL.Size(15, 15));
    var purpleIcon = new BMapGL.Icon("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='30' height='30'%3E%3Cpolygon points='15,0 30,30 0,30' fill='purple' /%3E%3C/svg%3E", new BMapGL.Size(15, 15));
    // 使用自定义图标创建一个标记
    var colorMap = {
        'Guide': 'red',
        'suxiaoge': 'blue',
        'zhengziming': 'purple',
    };


    var lastHeights = {'Guide': 0, 'suxiaoge': 0, 'zhengziming': 0};  // 初始化每个队员的高度为0
    // 初始化地图
    var map = new BMapGL.Map(mapDiv);
    map.centerAndZoom(new BMapGL.Point(116.280190, 40.049191), 19);
    map.enableScrollWheelZoom(true);

    stompClient.connect({}, function (frame) {
        console.log('Connected: ' + frame);

        // 订阅'/topic/iotdata'，当收到消息时更新GPS数据
        stompClient.subscribe('/topic/iotdata', function (gpsData) {
            showGpsData(JSON.parse(gpsData.body));

            update(parseFloat(JSON.parse(gpsData.body).height), JSON.parse(gpsData.body).name);
            if ((JSON.parse(gpsData.body).name) == 'Guide') {
                updateOxygen(parseFloat(JSON.parse(gpsData.body).bo));
                updateHeart(parseFloat(JSON.parse(gpsData.body).heartbeat));
            }
            if ((JSON.parse(gpsData.body).name) == 'suxiaoge') {
                updateOxygen2(parseFloat(JSON.parse(gpsData.body).bo));
                updateHeart2(parseFloat(JSON.parse(gpsData.body).heartbeat));
            }
            if ((JSON.parse(gpsData.body).name) == 'zhengziming') {
                updateOxygen3(parseFloat(JSON.parse(gpsData.body).bo));
                updateHeart3(parseFloat(JSON.parse(gpsData.body).heartbeat));
            }

        });
        stompClient.send("/app/iotdata", {}, JSON.stringify({'test': 'test'}));
    });


    function update(height, name) {
        lastHeights[name] = height; // 更新队员的高度
        option.series[0].data[0].value = lastHeights['Guide'];
        option.series[0].data[0].itemStyle.color = colorMap['Guide'];
        option.series[0].data[1].value = lastHeights['suxiaoge'];
        option.series[0].data[1].itemStyle.color = colorMap['suxiaoge'];
        option.series[0].data[2].value = lastHeights['zhengziming'];
        option.series[0].data[2].itemStyle.color = colorMap['zhengziming'];
        myChart.setOption(option);
    }

    // // 显示GPS数据
    // function getCenterPoint(pointsArray) {
    //     var totalLat = 0.0;
    //     var totalLng = 0.0;
    //
    //     for (var i = 0; i < pointsArray.length; i++) {
    //         totalLat += pointsArray[i].lat;
    //         console.log('=============================================================================')
    //         console.log(pointsArray[i].lat)
    //         totalLng += pointsArray[i].lng;
    //
    //     }
    //
    //     return new BMapGL.Point(totalLng / pointsArray.length, totalLat / pointsArray.length);
    // }
    var guideData = null;
    var suxiaogeData = null;
    var lvfuyuanData = null;

    function showGpsData(gpsData) {
        // 确保gpsData是非空并且包含name属性
        if (!gpsData || !gpsData.name) return;
        if (Math.abs(gpsData.longitude) < 5 || Math.abs(gpsData.latitude) < 5) return;

        var point = new BMapGL.Point(gpsData.longitude, gpsData.latitude);

        // 根据name来选择颜色和添加点
        switch (gpsData.name) {
            case 'Guide':
                // 确保gpsData包含有效的longitude和latitude
                if (!gpsData.longitude || !gpsData.latitude) break;

                guideData = gpsData;
                points.push(point); // 添加新的点到points数组
                if (marker) {
                    map.removeOverlay(marker);  // 如果存在，清除旧的标记
                }
                marker = new BMapGL.Marker(point, {icon: redIcon});
                map.setCenter(point);  // 设置地图中心为新的点
                map.addOverlay(marker);  // 添加新的标记
                // 如果 polyline 不存在，创建它
                if (!polyline) {
                    polyline = new BMapGL.Polyline(points, {strokeColor: "red", strokeWeight: 2, strokeOpacity: 0.5});
                    map.addOverlay(polyline);
                } else {
                    // 更新和重绘Polyline
                    polyline.setPath(points);
                }
                break;
            case 'suxiaoge':
                if (!gpsData.longitude || !gpsData.latitude) break;

                suxiaogeData = gpsData;
                points2.push(point);
                if (marker2) {
                    map.removeOverlay(marker2);
                }
                marker2 = new BMapGL.Marker(point, {icon: blueIcon});
                map.setCenter(point);  // 设置地图中心为新的点
                map.addOverlay(marker2);
                if (!polyline2) {
                    polyline2 = new BMapGL.Polyline(points2, {
                        strokeColor: "blue",
                        strokeWeight: 2,
                        strokeOpacity: 0.5
                    });
                    map.addOverlay(polyline2);
                } else {
                    polyline2.setPath(points2);
                }
                break;
            case 'zhengziming':
                if (!gpsData.longitude || !gpsData.latitude) break;

                lvfuyuanData = gpsData;
                points3.push(point);
                if (marker3) {
                    map.removeOverlay(marker3);
                }
                marker3 = new BMapGL.Marker(point, {icon: purpleIcon});
                map.setCenter(point);  // 设置地图中心为新的点
                map.addOverlay(marker3);
                if (!polyline3) {
                    polyline3 = new BMapGL.Polyline(points3, {
                        strokeColor: "purple",
                        strokeWeight: 2,
                        strokeOpacity: 0.5
                    });
                    map.addOverlay(polyline3);
                } else {
                    polyline3.setPath(points3);
                }
                break;
            default:
                // 默认情况
                break;
        }
        // var centerPoint = getCenterPoint([...points, ...points2,...points3]); // 将这里替换为所有points的数组
        // map.centerAndZoom(centerPoint, 19);

        var geocoder = new BMapGL.Geocoder();

        function getLocationPromise(point) {
            return new Promise((resolve, reject) => {
                geocoder.getLocation(point, function (result) {
                    var address = result ? result.address : "unknown";
                    resolve(address);
                });
            });
        }

        function createOrUpdateUserElement(name, longitude, latitude, address) {
            console.log(userData);

            // 如果用户不存在，创建新的div元素
            if (!(name in userData)) {
                userData[name] = document.createElement('div');
                gpsDataDiv.appendChild(userData[name]);
            }

            // 更新用户的数据
            userData[name].innerHTML = name + "所在位置：经度: " + longitude + ", 纬度: " + latitude + ", 地点: " + address;
        }

        console.log(guideData + "    " + suxiaogeData + "      " + lvfuyuanData);

        // 使用 async/await 顺序执行
        async function getLocationData() {
            if (guideData) {
                var guidePoint = new BMapGL.Point(guideData.longitude, guideData.latitude);
                var guideAddress = await getLocationPromise(guidePoint);
                createOrUpdateUserElement(' 导游', guideData.longitude, guideData.latitude, guideAddress);
            }

            if (suxiaogeData) {
                var suxiaogePoint = new BMapGL.Point(suxiaogeData.longitude, suxiaogeData.latitude);
                var suxiaogeAddress = await getLocationPromise(suxiaogePoint);
                createOrUpdateUserElement('苏晓格', suxiaogeData.longitude, suxiaogeData.latitude, suxiaogeAddress);
            }

            if (lvfuyuanData) {
                var lvfuyuanPoint = new BMapGL.Point(lvfuyuanData.longitude, lvfuyuanData.latitude);
                var lvfuyuanAddress = await getLocationPromise(lvfuyuanPoint);
                createOrUpdateUserElement('郑梓铭', lvfuyuanData.longitude, lvfuyuanData.latitude, lvfuyuanAddress);
            }
        }

        getLocationData();
    }

    window.onload = function () {
        fetch('/api/get_username')
            .then(response => response.json())
            .then(data => {
                document.getElementById('username').textContent = data.username;
            });
        var teamStatusContent = document.getElementById('team-status-content');
        for (var i = 0; i < teamList.length; i++) {
            var teamItem = document.createElement('div');
            teamItem.className = 'team-item'; // use the new class

            var teamName = document.createElement('span');
            teamName.textContent = teamList[i].teamName;
            teamName.style.marginRight = '20px'; // add some space between the team name and the guide name
            teamItem.appendChild(teamName);

            var guideName = document.createElement('span');
            guideName.textContent = teamList[i].guideName;
            guideName.style.color = 'white'; // make the guide name blue
            teamItem.appendChild(guideName);


            var teamDetail = document.createElement('div');
            teamDetail.className = 'team-detail';

            if (i === 0) { // 针对队伍1做特殊处理
                var teamStatus = document.createElement('div');  // 创建一个新元素用来显示队伍状态
                teamStatus.style.width = '100%'; // 设置宽度为100%
                teamStatus.style.height = 'auto'; // 设置高度自动，也可以设为固定的像素值
                teamDetail.appendChild(teamStatus);  // 将队伍状态添加到队伍详情部分

                var gpsDataDiv = document.createElement('div');
                gpsDataDiv.id = 'gpsData';

                var legendDiv = document.createElement('div');
                legendDiv.innerHTML = `
<ul class="legend" style="list-style: none; padding: 0; display: flex; justify-content: center; align-items: center; gap: 20px;">
    <li class="red" style="margin-bottom: 10px; padding-left: 20px; position: relative;">
        导游
        <span style="position: absolute; left: 0; width: 12px; height: 12px; background-color: red;"></span>
    </li>
    <li class="blue" style="margin-bottom: 10px; padding-left: 20px; position: relative;">
        苏晓格
        <span style="position: absolute; left: 0; width: 12px; height: 12px; background-color: blue;"></span>
    </li>
    <li class="purple" style="margin-bottom: 10px; padding-left: 20px; position: relative;">
        郑梓铭
        <span style="position: absolute; left: 0; width: 12px; height: 12px; background-color: purple;"></span>
    </li>
</ul>
`;

                var mapAndBarChartContainer = document.createElement('div');
                mapAndBarChartContainer.style.display = 'flex';
                mapAndBarChartContainer.style.width = '10000px';
                mapAndBarChartContainer.style.height = '500px';

                var mapDiv = document.createElement('div');
                mapDiv.id = 'allmap';
                mapDiv.style.width = '750px';
                mapDiv.style.height = '500px';

                var barChartDiv = document.createElement('div');
                barChartDiv.id = 'barChart';
                barChartDiv.style.width = '450px';
                barChartDiv.style.height = '500px';
                barChartDiv.style.marginLeft = '50px';

                mapAndBarChartContainer.appendChild(mapDiv);
                mapAndBarChartContainer.appendChild(barChartDiv);


                var hbANDooContainer = document.createElement('div'); // 新建一个容器来放地图和柱状图
                // 创建标题
                var title = document.createElement('h2');
                title.textContent = '导游心率血氧状态';
                title.style.textAlign = 'center'; // 标题居中
                title.style.color = '#333'; // 设置标题颜色
                title.style.padding = '10px 0'; // 上下填充，与上下元素的距离

// 将标题添加到hbANDooContainer的顶部
                hbANDooContainer.insertBefore(title, hbANDooContainer.firstChild);

// 其余代码...

                hbANDooContainer.style.display = 'flex'; // 使用flex布局
                hbANDooContainer.style.width = '100%'; // 宽度为100%
                hbANDooContainer.style.height = '500px'; // 设置一个固定高度
                hbANDooContainer.style.marginBottom = '30px';
                var oxygenChartDiv = document.createElement('div');
                oxygenChartDiv.id = 'oxygenChart';
                oxygenChartDiv.style.flex = '1';
                oxygenChartDiv.style.height = '500px';
                oxygenChartDiv.style.width = '500px';
                var heartBeatChartDiv = document.createElement('div');
                heartBeatChartDiv.id = 'heartBeatChart';
                heartBeatChartDiv.style.flex = '1';
                heartBeatChartDiv.style.height = '500px';
                heartBeatChartDiv.style.width = '500px';
                hbANDooContainer.appendChild(heartBeatChartDiv);
                hbANDooContainer.appendChild(oxygenChartDiv);
                hbANDooContainer.style.marginTop = '40px';
                // ==================================================================================================
                var hbANDooContainer2 = document.createElement('div'); // 新建一个容器来放地图和柱状图
                // 创建标题
                var title = document.createElement('h2');
                title.textContent = '苏晓格心率血氧状态';
                title.style.textAlign = 'center'; // 标题居中
                title.style.color = '#333'; // 设置标题颜色
                title.style.padding = '10px 0'; // 上下填充，与上下元素的距离
// 将标题添加到hbANDooContainer的顶部
                hbANDooContainer2.insertBefore(title, hbANDooContainer2.firstChild);
                hbANDooContainer2.style.display = 'flex'; // 使用flex布局
                hbANDooContainer2.style.width = '100%'; // 宽度为100%
                hbANDooContainer2.style.height = '500px'; // 设置一个固定高度
                hbANDooContainer2.style.marginBottom = '30px';
                var heartBeatChartDiv2 = document.createElement('div');
                heartBeatChartDiv2.id = 'heartBeatChart2';
                heartBeatChartDiv2.style.flex = '1';
                heartBeatChartDiv2.style.height = '500px';
                heartBeatChartDiv2.style.width = '500px';
                heartBeatChartDiv2.style.order = '1';
                var oxygenChartDiv2 = document.createElement('div');
                oxygenChartDiv2.id = 'oxygenChart2';
                oxygenChartDiv2.style.flex = '1';
                oxygenChartDiv2.style.height = '500px';
                oxygenChartDiv2.style.width = '500px';
                oxygenChartDiv2.style.order = '0';
                hbANDooContainer2.appendChild(heartBeatChartDiv2);
                hbANDooContainer2.appendChild(oxygenChartDiv2);
                hbANDooContainer2.style.marginTop = '40px';

                // ==================================================================================================
                var hbANDooContainer3 = document.createElement('div'); // 新建一个容器来放地图和柱状图
                // 创建标题
                var title = document.createElement('h2');
                title.textContent = '郑梓铭心率血氧状态';
                title.style.textAlign = 'center'; // 标题居中
                title.style.color = '#333'; // 设置标题颜色
                title.style.padding = '10px 0'; // 上下填充，与上下元素的距离
// 将标题添加到hbANDooContainer的顶部
                hbANDooContainer3.insertBefore(title, hbANDooContainer3.firstChild);
                hbANDooContainer3.style.display = 'flex'; // 使用flex布局
                hbANDooContainer3.style.width = '100%'; // 宽度为100%
                hbANDooContainer3.style.height = '500px'; // 设置一个固定高度
                hbANDooContainer3.style.marginBottom = '30px';
                var oxygenChartDiv3 = document.createElement('div');
                oxygenChartDiv3.id = 'oxygenChart3';
                oxygenChartDiv3.style.flex = '1';
                oxygenChartDiv3.style.height = '500px';
                oxygenChartDiv3.style.width = '500px';
                var heartBeatChartDiv3 = document.createElement('div');
                heartBeatChartDiv3.id = 'heartBeatChart3';
                heartBeatChartDiv3.style.flex = '1';
                heartBeatChartDiv3.style.height = '500px';
                heartBeatChartDiv3.style.width = '500px';
                hbANDooContainer3.appendChild(heartBeatChartDiv3);
                hbANDooContainer3.appendChild(oxygenChartDiv3);
                hbANDooContainer3.style.marginTop = '40px';
                teamDetail.appendChild(legendDiv);
                teamDetail.appendChild(gpsDataDiv);

                teamDetail.appendChild(mapAndBarChartContainer); // 将包含地图和柱状图的容器添加到teamDetail中
                teamDetail.appendChild(hbANDooContainer);// 将血氧图添加到teamDetail中，位于地图和柱状图的下面
                teamDetail.appendChild(hbANDooContainer2);
                teamDetail.appendChild(hbANDooContainer3);
                initGpsAndMap(gpsDataDiv, mapDiv, barChartDiv, oxygenChartDiv, heartBeatChartDiv, heartBeatChartDiv2, oxygenChartDiv2, heartBeatChartDiv3, oxygenChartDiv3);
            } else {
                teamDetail.textContent = '队伍' + teamList[i].name + '的状态是：';
            }
            teamItem.setAttribute('data-index', i);

            teamItem.addEventListener('click', function () {
                var teamDetail = this.nextSibling; // 使用 nextSibling 来获取 teamDetail
                if (teamDetail.style.maxHeight === '0px') {
                    teamDetail.style.maxHeight = '100000px'; // 点击后露出足够的空间来显示内容
                    teamDetail.style.height = 'auto'; // 点击后允许内容决定高度
                    this.classList.add('expanded');  // 添加 expanded class
                } else {
                    teamDetail.style.maxHeight = '0px'; // 再次点击后隐藏内容
                    teamDetail.style.height = '0px'; // 再次点击后隐藏内容
                    this.classList.remove('expanded');  // 移除 expanded class
                }

            });

            teamStatusContent.appendChild(teamItem);
            teamStatusContent.appendChild(teamDetail); // 将 teamDetail 作为独立的元素添加
        }
    };


    function showPage(pageId) {
        // Hide all pages
        var pages = document.getElementsByClassName('section');
        for (var i = 0; i < pages.length; i++) {
            pages[i].style.display = 'none';
        }
        // Show the selected page
        document.getElementById(pageId).style.display = 'block';
    }
}