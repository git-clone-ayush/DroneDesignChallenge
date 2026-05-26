import socket
import threading
import time

ESP_IP = "192.168.4.1"
CMD_PORT = 4210
TLM_PORT = 4211

cmd_id = 1

def telemetry_listener():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind(("", TLM_PORT))
    print(f"[TLM] Listening on UDP port {TLM_PORT} ...")
    while True:
        data, addr = sock.recvfrom(4096)
        print(data.decode(errors="ignore").rstrip())

def send_cmd(sock, text, retries=3, timeout=0.3):
    global cmd_id
    my_id = cmd_id
    cmd_id += 1

    msg = f"CMD {my_id} {text}\n".encode()
    sock.settimeout(timeout)

    for attempt in range(retries):
        sock.sendto(msg, (ESP_IP, CMD_PORT))
        try:
            data, addr = sock.recvfrom(512)
            s = data.decode(errors="ignore").strip()
            if s.startswith(f"ACK {my_id}"):
                print("[ACK]", s)
                return True
            else:
                print("[ACK?]", s)
        except socket.timeout:
            print(f"[WARN] No ACK (try {attempt+1}/{retries})")
    return False

def main():
    # Start telemetry thread
    t = threading.Thread(target=telemetry_listener, daemon=True)
    t.start()

    # Socket for commands + ACKs
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind(("", 0))  # any local port

    print("\nType commands (examples):")
    print("  interval 3000")
    print("  thr all 2600")
    print("  thr 2 2500")
    print("  delays 250 400")
    print("  drop 3")
    print("  debug 1\n")

    # Important: send one command first so ESP learns your IP for telemetry.
    send_cmd(sock, "debug 1")

    while True:
        line = input("> ").strip()
        if not line:
            continue
        if line in ("quit", "exit"):
            break
        ok = send_cmd(sock, line)
        if not ok:
            print("[ERR] command failed (no ACK)")

if __name__ == "__main__":
    main()
