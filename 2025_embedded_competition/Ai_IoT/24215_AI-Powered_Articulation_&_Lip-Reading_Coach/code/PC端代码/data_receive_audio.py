import socket
import os

SAVE_DIR = r"E:\system\desktop\qiansai\resource\audio_input"
os.makedirs(SAVE_DIR, exist_ok=True)

HOST = '0.0.0.0'
PORT = 50000
BUFFER_SIZE = 4096

print(f"Listening on {HOST}:{PORT}...")

with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
    s.bind((HOST, PORT))
    s.listen()
    print(f"Waiting for connection on port {PORT}...")

    conn, addr = s.accept()
    with conn:
        print('Connected by', addr)

        # 接收文件名长度
        size_t_size = 4  # 如果设备是 32 位系统，请设为 4；如果是 64 位，可改为 8
        filename_len_bytes = conn.recv(size_t_size)
        if not filename_len_bytes:
            print("Error: No filename length received.")
            exit()

        # 假设设备是 32 位系统，使用 unsigned int 解析
        import struct
        filename_len = struct.unpack('I', filename_len_bytes)[0]  # 'I' = 4字节无符号整数

        print(f"Expecting filename of length: {filename_len}")

        # 接收文件名
        filename = b''
        while len(filename) < filename_len:
            chunk = conn.recv(filename_len - len(filename))
            if not chunk:
                print("Connection closed before receiving full filename.")
                exit()
            filename += chunk
        filename = filename.decode('utf-8')
        print(f"Receiving file: {filename}")

        # 构造保存路径，并将.aac后缀转换为.wav
        base_name = os.path.basename(filename)
        if base_name.lower().endswith('.aac'):
            base_name = base_name[:-4] + '.wav'
        save_path = os.path.join(SAVE_DIR, base_name)

        # 接收文件内容
        with open(save_path, 'wb') as f:
            while True:
                data = conn.recv(BUFFER_SIZE)
                if not data:
                    break
                f.write(data)

        print(f"File saved to: {save_path}")
        # 只保留音频的最后5秒
        try:
            from pydub import AudioSegment
            audio = AudioSegment.from_file(save_path)
            duration_ms = len(audio)
            last_5s = audio[-5000:] if duration_ms > 5000 else audio
            last_5s.export(save_path, format="wav")
            print(f"Trimmed to last 5 seconds: {save_path}")
        except Exception as e:
            print(f"[WARN] 裁剪音频失败: {e}")
