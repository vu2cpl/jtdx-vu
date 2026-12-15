# TCI server: FT8 band with scripted DX periods. usage: fade_sim.py SIGDIR LOG PORT WAIT "0:cq,6:other" TOTALPERIODS
import sys, os, array, random, time, threading, socket, struct, wave, math
sys.path.insert(0, "/Users/manoj/projects/JTDX/tools")
import ft2_tci_sim as S
from tci_player import upsample4
sigdir, logf, port, wait, sched, total = sys.argv[1], sys.argv[2], int(sys.argv[3]), float(sys.argv[4]), sys.argv[5], int(sys.argv[6])
S.log = open(logf, "a", buffering=1)
TP = float(os.environ.get("PERIOD", "15"))   # period length: 15 FT8, 7.5 FT4
if os.environ.get("VFO"): S.state["vfo:0,0"] = S.state["vfo:0,1"] = os.environ["VFO"]   # off the FT8 calling frequencies: Hound mode stays on
def load(n):
    w = wave.open(os.path.join(sigdir, n + ".wav")); raw = array.array("h"); raw.frombytes(w.readframes(w.getnframes()))
    a = upsample4([v / 32768.0 for v in raw]); st = array.array("f", bytes(8 * len(a))); st[0::2] = a; st[1::2] = a; return st
T0 = math.ceil((time.time() + wait) / 30) * 30
plan = []
for it in sched.split(","):
    p, n = it.split(":"); plan.append((T0 + TP * int(p), load(n), n))
    S.log.write("plan %s period %s at %s\n" % (n, p, time.strftime("%H:%M:%S", time.gmtime(T0 + TP * int(p)))))
t_end = T0 + TP * total
print("T0", time.strftime("%H:%M:%S", time.gmtime(T0)), flush=True)
s = socket.socket(); s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1); s.bind(("127.0.0.1", port)); s.listen(5)
def acc():
    while True:
        c, _ = s.accept(); threading.Thread(target=S.serve, args=(c,), daemon=True).start()
threading.Thread(target=acc, daemon=True).start()
B = S.BLOCK; FS = 48000
rnd = random.Random(1); noise = array.array("f", [rnd.gauss(0, 0.01) for _ in range(FS * 4 * 2)])
hdr = struct.pack("<16I", 0, FS, 3, 0, 0, B * 2, 1, 2, *([0] * 8)); n = len(hdr) + B * 8
wshdr = bytes([0x82, 126]) + struct.pack(">H", n)
dt = B / FS; t0 = time.time(); k = 0
while True:
    bt = t0 + k * dt
    if bt >= t_end: break
    d = bt - time.time()
    if d > 0: time.sleep(d)
    off = rnd.randrange(0, len(noise) // 2 - B - 1) * 2
    block = array.array("f", noise[off:off + B * 2])
    for ts, sig, _ in plan:
        if ts + TP < bt or ts > bt + dt: continue
        so = int(round((bt - ts) * FS)) * 2
        lo, hi = max(0, -so), min(B * 2, len(sig) - so)
        for i in range(lo, hi): block[i] += sig[so + i]
    payload = wshdr + hdr + block.tobytes()
    with S.clients_lock: cl = list(S.clients)
    for me in cl:
        if me[2]:
            try:
                with me[1]: me[0].sendall(payload)
            except OSError: me[2] = False
    k += 1
print("done", flush=True)
