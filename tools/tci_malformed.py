#!/usr/bin/env python3
"""JTDX-VU: TCI server (tools/ft2_tci_sim.py's) that, once a client is
connected, sends short and malformed messages - missing fields, values
without a decimal point, empty fields - to check TCITransceiver skips them
instead of crashing (VU2CPL rc18-priv crash, 11-12-2026).
usage: tci_malformed.py PORT LOG SECONDS"""
import sys, os, socket, threading, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ft2_tci_sim as S
port, logf, secs = int(sys.argv[1]), sys.argv[2], float(sys.argv[3])
S.log = open(logf, "a", buffering=1)
BAD = ["rx_smeter:0;", "rx_smeter:0,0;", "rx_sensors:0;", "rx_sensors:0,-80;",
       "tx_sensors:0,1;", "tx_sensors:0,-30,0,12,1;", "swr:1;", "power:7;", "swr:;", "power:;",
       "vfo:0,0;", "vfo:0;", "vfo:0,1,;", "modulation:0;", "modulation:;", "split_enable:0;",
       "trx:0;", "rx_enable:1;", "drive:;", "audio_start:;", "protocol:;", "device:;", ":;", ";;;", ":::;", ",,,;",
       "tx_sensors:0,1.5,2,3.5,1.2;"]
s = socket.socket(); s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1); s.bind(("127.0.0.1", port)); s.listen(5)
def acc():
    while True:
        c, _ = s.accept(); threading.Thread(target=S.serve, args=(c,), daemon=True).start()
threading.Thread(target=acc, daemon=True).start()
t_end = time.time() + secs; sent = False
while time.time() < t_end:
    time.sleep(1)
    with S.clients_lock: cl = list(S.clients)
    if cl and not sent:
        time.sleep(5)
        for m in BAD:
            for me in cl:
                with me[1]: me[0].sendall(S.frame(m))
            S.log.write("%.3f sent bad %s\n" % (time.time(), m)); time.sleep(0.2)
        sent = True
print("sent" if sent else "no client", flush=True)
