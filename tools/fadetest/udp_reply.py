# answer the first decode containing MATCH with a UDP Reply (as a double-click). usage: udp_reply.py PORT MATCH LOG
import socket, struct, sys
port, match, logf = int(sys.argv[1]), sys.argv[2], sys.argv[3]
log = open(logf, "a", buffering=1)
s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.bind(("127.0.0.1", port))
done = False
def qstr(b, i):
    n = struct.unpack(">I", b[i:i+4])[0]
    if n == 0xffffffff: return b"", i + 4
    return b[i+4:i+4+n], i + 4 + n
while True:
    d, addr = s.recvfrom(65536)
    magic, schema, typ = struct.unpack(">III", d[:12]); cid, i = qstr(d, 12)
    if typ != 2: continue
    new = d[i]; i += 1
    tm, snr, dtv, df = struct.unpack(">IidI", d[i:i+20]); i += 20
    mode, i = qstr(d, i); msg, i = qstr(d, i)
    log.write("decode %d %d %.1f %d %s %s\n" % (tm, snr, dtv, df, mode.decode(), msg.decode()))
    if not done and match in msg.decode():
        q = lambda b: struct.pack(">I", len(b)) + b
        p = struct.pack(">III", 0xadbccbda, schema, 4) + q(cid) + struct.pack(">IidI", tm, snr, dtv, df) + q(mode) + q(msg) + b"\x00\x00"
        s.sendto(p, addr); done = True; log.write("REPLY sent\n")
