#!/usr/bin/env python3
"""Host control client for the PSP Wi-Fi dev daemon (port 9999)."""

import os
import socket
import sys
import time

PORT = 9999


def connect(ip: str, timeout: float = 10.0) -> socket.socket:
    return socket.create_connection((ip, PORT), timeout=timeout)


def recv_line(sock: socket.socket) -> str:
    buf = bytearray()
    while True:
        ch = sock.recv(1)
        if not ch:
            break
        if ch == b"\n":
            break
        if ch != b"\r":
            buf.extend(ch)
    return buf.decode("utf-8", errors="replace")


def recv_exact(sock: socket.socket, n: int) -> bytes:
    buf = bytearray()
    while len(buf) < n:
        chunk = sock.recv(n - len(buf))
        if not chunk:
            raise RuntimeError(f"Connection closed early ({len(buf)}/{n} bytes)")
        buf.extend(chunk)
    return bytes(buf)


def cmd_simple(ip: str, line: str) -> str:
    with connect(ip) as s:
        s.sendall((line + "\n").encode("ascii"))
        return recv_line(s)


def cmd_logs(ip: str) -> str:
    with connect(ip) as s:
        s.sendall(b"LOGS\n")
        hdr = recv_line(s)
        if not hdr.startswith("OK "):
            raise RuntimeError(f"Unexpected header: {hdr}")
        size = int(hdr.split()[1])
        data = recv_exact(s, size)
        return data.decode("utf-8", errors="replace")


def cmd_upload(ip: str, command: str, filepath: str) -> str:
    data = open(filepath, "rb").read()
    with connect(ip, timeout=60.0) as s:
        s.sendall(f"{command} {len(data)}\n".encode("ascii"))
        ready = recv_line(s)
        if ready != "READY":
            raise RuntimeError(f"Upload rejected: {ready}")
        sent = 0
        t0 = time.monotonic()
        while sent < len(data):
            chunk = data[sent : sent + 16384]
            s.sendall(chunk)
            sent += len(chunk)
        resp = recv_line(s)
        dt = max(time.monotonic() - t0, 0.001)
        print(f"Uploaded {len(data)} bytes in {dt:.2f}s ({len(data)/1024/dt:.1f} KB/s): {resp}")
        return resp


def wait_for_online(ip: str, timeout: float = 45.0) -> str:
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            with connect(ip, timeout=2.0) as s:
                s.sendall(b"PING\n")
                resp = recv_line(s)
                if resp.startswith("OK PONG"):
                    return resp
        except OSError:
            pass
        time.sleep(0.5)
    raise RuntimeError(f"PSP at {ip}:{PORT} did not come back within {timeout:.0f}s")


def main() -> int:
    if len(sys.argv) < 3:
        print(
            "Usage:\n"
            "  psp-ctl.py <ip> ping\n"
            "  psp-ctl.py <ip> stat\n"
            "  psp-ctl.py <ip> logs\n"
            "  psp-ctl.py <ip> clear\n"
            "  psp-ctl.py <ip> restart\n"
            "  psp-ctl.py <ip> push <EBOOT.PBP>\n"
            "  psp-ctl.py <ip> put <relpath> <localfile>\n"
            "  psp-ctl.py <ip> deploy <EBOOT.PBP>  (push + restart + wait)",
            file=sys.stderr,
        )
        return 2

    ip = sys.argv[1]
    action = sys.argv[2].lower()

    if action == "ping":
        print(cmd_simple(ip, "PING"))
    elif action == "stat":
        print(cmd_simple(ip, "STAT"))
    elif action == "logs":
        sys.stdout.write(cmd_logs(ip))
    elif action == "clear":
        print(cmd_simple(ip, "CLEAR"))
    elif action == "restart":
        print(cmd_simple(ip, "RESTART"))
    elif action == "push":
        cmd_upload(ip, "PUSH", sys.argv[3])
    elif action == "put":
        cmd_upload(ip, f"PUT {sys.argv[3]}", sys.argv[4])
    elif action == "deploy":
        eboot = sys.argv[3]
        if not os.path.isfile(eboot):
            raise RuntimeError(f"Not found: {eboot}")
        resp = cmd_upload(ip, "PUSH", eboot)
        if not resp.startswith("OK WRITTEN"):
            raise RuntimeError(f"Push failed: {resp}")
        print("Restarting PSP:", cmd_simple(ip, "RESTART"))
        time.sleep(2.5)
        print("Back online:", wait_for_online(ip))
    elif action == "key":
        if len(sys.argv) < 4:
            print("Usage: psp-ctl.py <ip> key <left|right|up|down|enter|space|esc>", file=sys.stderr)
            return 2
        print(cmd_simple(ip, f"KEY {sys.argv[3]}"))
    else:
        print(f"Unknown action: {action}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
