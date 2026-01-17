import subprocess
import os
import pathlib
import sys
import time

# ==============================================================================
# 用户配置区
# ==============================================================================
# 1. voicefixer 的输入音频文件
AUDIO_DIR = r"E:\system\desktop\qiansai\resource\audio_input"  # 指定音频目录
# 自动查找目录下第一个wav文件，如果没有则等待直到有文件为止
import time
wait_seconds = 0
while True:
    _audio_files = [f for f in os.listdir(AUDIO_DIR) if f.lower().endswith('.wav')]
    if _audio_files:
        break
    if wait_seconds == 0:
        print(f"[等待] 在目录 {AUDIO_DIR} 下未找到任何wav音频文件，等待音频传入...")
    time.sleep(1)
    wait_seconds += 1
    if wait_seconds % 10 == 0:
        print(f"[等待] 已等待 {wait_seconds} 秒，仍未检测到音频文件...")
INPUT_AUDIO_FILE = os.path.join(AUDIO_DIR, _audio_files[0])
# 2. 包含 main.py 的 chaplin 项目目录
CHAPLIN_DIR = r"E:\chaplin"
# 3. lip-sync 模型需要处理的视频文件
VIDEO_DIR = r"E:\system\desktop\qiansai\resource\video_final"  # 指定视频目录
_video_files = [f for f in os.listdir(VIDEO_DIR) if f.lower().endswith('.mp4')]
if not _video_files:
    raise FileNotFoundError(f"在目录 {VIDEO_DIR} 下未找到任何mp4视频文件！")
INPUT_VIDEO_FILE = os.path.join(VIDEO_DIR, _video_files[0])
# 4. mockvox 模型ID
MODEL_ID = "20250621095306407954.edc4a36c.c58b78dfe48a4b30b6aa0b28a6b14e54"
# 5. 中间文件和最终文件的输出目录
OUTPUT_BASE_DIR = r"E:\auto_output" 

# ==============================================================================
# 脚本主逻辑
# ==============================================================================

def print_step(message):
    """打印步骤标题"""
    print("\n" + "="*80)
    print(f"下一步: {message}")
    print("="*80)

def print_info(message):
    """打印普通信息"""
    print(f"[信息] {message}")

def print_success(message):
    """打印成功信息"""
    print(f"[成功] {message}")

def print_error(message):
    """打印错误信息并退出"""
    print(f"[错误] {message}", file=sys.stderr)
    sys.exit(1)

def run_command(command, cwd=None, shell=False):
    """执行一个命令，等待其完成，并返回结果"""
    print_info(f"执行命令: {' '.join(command)}")
    try:
        process = subprocess.run(
            command,
            check=True,       
            capture_output=True, 
            text=True,        
            cwd=cwd,          
            shell=shell      
        )
        print_info("命令输出:\n" + process.stdout)
        if process.stderr:
            print_info("命令错误流输出:\n" + process.stderr)
        return process.stdout
    except subprocess.CalledProcessError as e:
        error_message = f"命令执行失败，退出码 {e.returncode}\n"
        error_message += f"命令: {' '.join(e.cmd)}\n"
        error_message += f"标准输出:\n{e.stdout}\n"
        error_message += f"标准错误:\n{e.stderr}\n"
        print_error(error_message)
    except FileNotFoundError:
        print_error(f"命令 '{command[0]}' 未找到。请确保程序已正确安装并在系统PATH中。")

def convert_win_to_wsl_path(windows_path):
    """将Windows路径转换为WSL可以访问的路径"""
    p = pathlib.Path(windows_path)
    drive = p.drive.lower().replace(':', '')
    wsl_path = f"/mnt/{drive}/{p.relative_to(p.anchor).as_posix()}"
    print_info(f"转换Windows路径 '{windows_path}' 为 WSL路径 '{wsl_path}'")
    return wsl_path

def main():
    """主执行函数"""
    # --- 建输出目录 ---
    print_step("初始化和路径设置")
    output_dir = pathlib.Path(OUTPUT_BASE_DIR)
    output_dir.mkdir(parents=True, exist_ok=True)
    print_success(f"输出目录已确认: {output_dir}")

    path1_voicefixer_output = output_dir / "step1_voicefixed_audio.wav"

    # --- 运行 voicefixer ---
    print_step("运行 voicefixer 处理音频")
    voicefixer_command = [
    sys.executable,  
    "-m",         
    "voicefixer",
    "--infile", str(pathlib.Path(INPUT_AUDIO_FILE).resolve()),
    "--outfile", str(path1_voicefixer_output.resolve())
    ]
    run_command(voicefixer_command)
    print_success(f"voicefixer 处理完成，输出文件: {path1_voicefixer_output}")

    # --- 运行 uv run (lip-sync) 并捕获内容 ---
    print_step("运行唇形同步模型 (uv run)")
    
    uv_command = [
        "uv", "run",
        "--with-requirements", "requirements.txt",
        "--python", "3.12",
        "main.py", "config_filename=./configs/LRS3_V_WER19.1.ini", "detector=mediapipe"
    ]
    
    input_for_uv = f"2\n{pathlib.Path(INPUT_VIDEO_FILE).resolve()}\n"
    
    print_info(f"将在目录 '{CHAPLIN_DIR}' 中执行命令: {' '.join(uv_command)}")
    print_info(f"将向程序输入以下内容:\n---\n{input_for_uv}---")

    try:
        process = subprocess.Popen(
            uv_command,
            cwd=CHAPLIN_DIR,
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            shell=True 
        )
        
        stdout, stderr = process.communicate(input=input_for_uv, timeout=300)

        if process.returncode != 0:
            print_error(f"uv run 执行失败!\n标准输出:\n{stdout}\n标准错误:\n{stderr}")
        
        print_info(f"uv run 原始输出:\n{stdout}")

        # --- 解析输出，获取 内容 ---
        print_step("解析唇形同步模型的输出")
        last_period_index = stdout.rfind('.')
        if last_period_index != -1:
            content_1 = stdout[:last_period_index].strip()
            lines = [line.strip() for line in content_1.splitlines() if line.strip()]
            if lines:
                content_1 = lines[-1]
            print_success(f"成功提取到 '内容1': \"{content_1}\"")
        else:
            print_error("无法在uv run的输出中找到英文句号 '.' 来提取内容。")
            content_1 = ""

    except subprocess.TimeoutExpired:
        print_error("uv run 命令执行超时。")
    except FileNotFoundError:
        print_error(f"命令 'uv' 未找到。请确保您在正确的环境中运行此脚本，且uv已安装。")


    # --- 在WSL中运行 mockvox ---
    print_step("在WSL中运行 mockvox 生成最终音频")
    
    path1_wsl = convert_win_to_wsl_path(path1_voicefixer_output.resolve())
    
    mockvox_wsl_command = (
        f'source ~/.zshrc && '
        f'conda activate mockvox && '
        f'mockvox inference "{MODEL_ID}" {path1_wsl} "{content_1}" "{content_1}"'
    )
        
    wsl_command = [
        "wsl",
        "zsh", "-c", # 使用 zsh 来执行
        mockvox_wsl_command
    ]
    
    run_command(wsl_command)
    print_success("mockvox 命令已成功在WSL中执行！")

    # === 自动查找WSL输出目录下的第一个音频文件，拷贝到Windows目录并删除原文件 ===
    print_step("查找并移动mockvox输出音频到Windows目录，并删除WSL原文件")
    wsl_output_dir = "/home/tiantiantianyi/mockvox/data/output"
    win_target_dir = r"E:\system\desktop\qiansai\resource\audio_output"
    win_target_path_wsl = "/mnt/e/system/desktop/qiansai/resource/audio_output"
    find_command = [
        "wsl",
        "zsh", "-c",
        f'ls -1t {wsl_output_dir}/*.[Ww][Aa][Vv] 2>/dev/null | head -n 1'
    ]
    output = run_command(find_command)
    wsl_first_audio = output.strip().split('\n')[0] if output else None
    if not wsl_first_audio:
        print_error(f"未在WSL输出目录 {wsl_output_dir} 下找到任何wav音频文件！")
    filename = os.path.basename(wsl_first_audio)
    win_target_path = os.path.join(win_target_dir, filename)
    win_target_path_wsl_full = f"{win_target_path_wsl}/{filename}"
    copy_command = [
        "wsl", "cp", wsl_first_audio, win_target_path_wsl_full
    ]
    run_command(copy_command)
    print_success(f"mockvox输出音频已拷贝到: {win_target_path}")
    rm_command = [
        "wsl", "rm", wsl_first_audio
    ]
    run_command(rm_command)
    print_success(f"WSL输出目录下的原音频文件已删除: {wsl_first_audio}")
    print("\n" + "*"*25 + " 自动化流程全部完成! " + "*"*25)


if __name__ == "__main__":
    main()