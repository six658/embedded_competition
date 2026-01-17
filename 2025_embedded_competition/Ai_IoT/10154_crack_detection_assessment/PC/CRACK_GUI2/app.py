from socket import gethostbyname, gethostname
from flask import Flask, render_template, make_response
from threading import Thread
import socket
from datetime import datetime
from collections import defaultdict
import matplotlib.pyplot as plt
import io
import base64
import pandas as pd
from io import StringIO
import json

app = Flask(__name__)
app.secret_key = 'your_secret_key_here'

TYPE_COLORS = {
    0: '#FF9999',  # 类型0颜色
    1: '#66B2FF',  # 类型1颜色
    2: '#99FF99',  # 类型2颜色
    3: '#FFCC99',  # 类型3颜色
    4: '#c2c2f0'  # 类型4颜色
}

def get_color_for_type(crack_type):
    return TYPE_COLORS.get(crack_type, '#999999')  # 默认灰色


# 数据结构初始化
connection_status = {
    "connected": False,
    "client_ip": None,
    "last_active": None
}

crack_data = {
    "by_type": defaultdict(int),
    "by_area": [],
    "raw_data": [],
    "type_names": {
        0: "Transverse",
        1: "Pits",
        2: "Vertical",
        3: "Complex",
        4: "Repair"
    }
}


def print_connection_status():
    status = connection_status
    print(f"\n{'=' * 40}")
    print("当前连接状态:")
    print(f"连接状态: {'✅ 已连接' if status['connected'] else '❌ 未连接'}")
    print(f"客户端IP: {status['client_ip'] or '无'}")
    print(f"最后活跃: {status['last_active'] or '无记录'}")
    print(f"裂缝数据总数: {len(crack_data['raw_data'])}")
    print('=' * 40 + '\n')


def init_data():
    return {
        "by_type": defaultdict(int),
        "by_area": [],
        "raw_data": [],
        "type_names": {
            0: "Transverse",  # Unknown
            1: "Pits",       # Vertical
            2: "Vertical",    # Pits
            3: "Complex",
            4: "Repair",
            - 1: "Unknown"  # 明确添加Unknown类型
        }
    }


# TCP服务器线程
def start_tcp_server():
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(('0.0.0.0', 8088))
    s.listen(1)
    print("✅ TCP服务器已启动 (0.0.0.0:8088)")
    print("等待ESP8266连接...")

    while True:
        conn, addr = None, None
        try:
            conn, addr = s.accept()
            connection_status.update({
                "connected": True,
                "client_ip": addr[0],
                "last_active": datetime.now().strftime("%H:%M:%S")
            })
            print(f"\n🔗 新客户端连接: {addr[0]}:{addr[1]}")
            print_connection_status()

            while True:
                data = conn.recv(1024).decode().strip()
                if not data:
                    print("⚠️ 收到空数据，客户端可能已断开")
                    break

                print(f"📥 原始数据: {data}")  # 打印原始接收数据

                if data.startswith("CRACK"):
                    parts = data.split(',')
                    if len(parts) >= 8:
                        entry = {
                            "time": datetime.now().strftime("%Y-%m-%d %H:%M:%S"),
                            # "type": int(parts[1]),
                            "type": int(parts[1]) if parts[1].isdigit() else -1,
                            # "type_name": parts[2],
                            "type_name": crack_data["type_names"].get(int(parts[1]), parts[2]),
                            "coords": f"({parts[3]},{parts[4]})-({parts[5]},{parts[6]})",
                            "area": int(parts[7])
                        }
                        crack_data["by_type"][entry["type"]] += 1
                        crack_data["by_area"].append(entry["area"])
                        crack_data["raw_data"].append(entry)

                        # 打印接收信息
                        print(f"📝 已记录裂缝数据:")
                        print(f"  类型: {entry['type_name']}({entry['type']})")
                        print(f"  坐标: {entry['coords']}")
                        print(f"  面积: {entry['area']} 像素")
                        print(f"  时间: {entry['time']}")
                        print_connection_status()

        except ConnectionResetError:
            print("⚠️ 客户端强制关闭连接")
        except Exception as e:
            print(f"⚠️ 处理错误: {type(e).__name__}: {e}")
        finally:
            if conn:
                conn.close()
            connection_status["connected"] = False
            print("⚠️ 客户端断开连接")
            print_connection_status()

def get_color_for_type(crack_type):
    if crack_type not in TYPE_COLORS:
        import hashlib
        color = '#' + hashlib.md5(str(crack_type).encode()).hexdigest()[:6]
        TYPE_COLORS[crack_type] = color
    return TYPE_COLORS[crack_type]

# 图表生成函数
def generate_charts():
    if not crack_data["raw_data"]:
        print("📊 无数据可生成图表")
        return None, None

    # 获取所有存在的类型，包括未知类型
    types = sorted(crack_data["by_type"].keys())
    counts = [crack_data["by_type"][t] for t in types]

    # 动态生成标签，处理未知类型
    labels = []
    for t in types:
        if t in crack_data["type_names"]:
            labels.append(f"{crack_data['type_names'][t]}({t})")
        else:
            # 处理未知类型
            crack_data["type_names"][t] = f"Unknown_{t}"  # 动态添加类型名称
            labels.append(f"Unknown({t})")

    colors = [get_color_for_type(t) for t in types]

    print(f"📊 正在生成图表 - 类型分布: {dict(zip(labels, counts))}")

    # 柱状图
    plt.figure(figsize=(8, 4))
    plt.bar(labels, counts, color=colors)
    # plt.title('裂缝类型分布')
    plt.title('Crack Type Distribution(Histogram))')
    plt.xticks(rotation=45)  # 旋转标签防止重叠
    bar_img = io.BytesIO()
    plt.savefig(bar_img, format='png', bbox_inches='tight')
    plt.close()

    # 饼图
    plt.figure(figsize=(6, 6))
    plt.pie(counts, labels=labels, colors=colors, autopct='%1.1f%%')
    plt.title('Crack Type Distribution(pie))')
    pie_img = io.BytesIO()
    plt.savefig(pie_img, format='png', bbox_inches='tight')
    plt.close()

    return (
        base64.b64encode(bar_img.getvalue()).decode(),
        base64.b64encode(pie_img.getvalue()).decode()
    )

def calculate_risk_level(count):
    if count > 50:
        return "高风险"
    elif count > 20:
        return "中风险"
    return "低风险"

def generate_report():
    report = {
        "total_cracks": 0,
        "type_distribution": {},
        "area_stats": {
            "average": 0,
            "max": 0,
            "min": 0
        },
        "time_period": "无数据",
        "risk_assessment": "无数据",
        "type_names": crack_data["type_names"]
    }

    if crack_data["raw_data"]:
        areas = crack_data["by_area"]
        report.update({
            "total_cracks": len(crack_data["raw_data"]),
            "type_distribution": dict(crack_data["by_type"]),
            "area_stats": {
                "average": sum(areas) / len(areas) if areas else 0,
                "max": max(areas) if areas else 0,
                "min": min(areas) if areas else 0
            },
            "time_period": f"{crack_data['raw_data'][0]['time']} 至 {crack_data['raw_data'][-1]['time']}",
            "risk_assessment": calculate_risk_level(len(crack_data["raw_data"])),
            "type_names": crack_data["type_names"]
        })

    print("📄 生成报告:")
    print(f"  总裂缝数: {report['total_cracks']}")
    print(f"  类型分布: {report['type_distribution']}")
    print(f"  风险评估: {report['risk_assessment']}")

    return report


@app.route('/')
def dashboard():
    try:
        print("\n🌐 收到仪表板访问请求")
        charts = generate_charts()
        report = generate_report()

        return render_template(
            'dashboard.html',
            status=connection_status,
            stats={
                "by_type": crack_data["by_type"],
                "recent": crack_data["raw_data"][-10:],
                **report
            },
            bar_chart=charts[0] if charts else None,
            pie_chart=charts[1] if charts else None
        )
    except Exception as e:
        print(f"⚠️ 渲染错误: {type(e).__name__}: {e}")
        return render_template('error.html', error=str(e))


@app.route('/export/csv')
def export_csv():
    try:
        print("\n📤 收到CSV导出请求")
        df = pd.DataFrame(crack_data["raw_data"])
        output = StringIO()
        df.to_csv(output, index=False)
        response = make_response(output.getvalue())
        response.headers["Content-Disposition"] = "attachment; filename=crack_data.csv"
        response.headers["Content-type"] = "text/csv"
        return response
    except Exception as e:
        print(f"⚠️ CSV导出错误: {type(e).__name__}: {e}")
        return str(e), 500


@app.route('/export/excel')
def export_excel():
    try:
        print("\n📤 收到Excel导出请求")
        df = pd.DataFrame(crack_data["raw_data"])
        output = io.BytesIO()
        with pd.ExcelWriter(output, engine='openpyxl') as writer:
            df.to_excel(writer, index=False)
        response = make_response(output.getvalue())
        response.headers["Content-Disposition"] = "attachment; filename=crack_data.xlsx"
        response.headers["Content-type"] = "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet"
        return response
    except Exception as e:
        print(f"⚠️ Excel导出错误: {type(e).__name__}: {e}")
        return str(e), 500


from urllib.parse import quote


@app.route('/export/report')
def export_report():
    try:
        if not crack_data["raw_data"]:
            return "无数据可生成报告", 404

        report = generate_report()

        report_content = f"""裂缝检测评估报告
============================
生成时间: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}

风险评估
----------------------------
当前检测周期: {report['time_period']}
总裂缝数量: {report['total_cracks']} 处
风险等级: {report['risk_assessment']}

============================"""

        # 创建响应
        response = make_response(report_content)
        filename = "report.txt"

        # 兼容浏览器的文件名
        encoded_filename = quote(filename.encode('utf-8'))
        response.headers["Content-Disposition"] = (
            f"attachment; "
            f"filename*=UTF-8''{encoded_filename}; "
            f"filename=\"{filename}\""
        )
        response.headers["Content-type"] = "text/plain; charset=utf-8"
        return response

    except Exception as e:
        print(f"⚠️ 报告生成错误: {type(e).__name__}: {e}")
        return f"报告生成失败: {str(e)}", 500


if __name__ == '__main__':
    crack_data = init_data()
    print("=" * 50)
    print("启动裂缝检测监控系统")
    print(f"Flask服务器: http://localhost:5004")
    print(f"TCP监听端口: 8088")
    print("=" * 50)

    Thread(target=start_tcp_server, daemon=True).start()
    # 自动获取本机局域网IP
    local_ip = gethostbyname(gethostname())
    # app.run(host='0.0.0.0', port=5004, debug=False)
    app.run(host=local_ip, port=5004, debug=False, threaded=True)


