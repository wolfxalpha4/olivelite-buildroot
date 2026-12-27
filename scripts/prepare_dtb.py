import struct
import subprocess
import sys

zimage_path, dtbo_path, out_image_gz, out_dtb = sys.argv[1:5]
k = open(zimage_path, "rb").read()
dtbs = []
idx = 0
while True:
    idx = k.find(b"\xd0\x0d\xfe\xed", idx)
    if idx == -1:
        break
    sz = struct.unpack(">I", k[idx + 4 : idx + 8])[0]
    if 10000 < sz < 2000000:
        dtbs.append((idx, sz))
    idx += 4

assert len(dtbs) >= 2, f"Expected >=2 DTBs in zImage, found {dtbs}"
with open(out_image_gz, "wb") as f:
    f.write(k[: dtbs[0][0]])

olive_dtb = None
for off, sz in dtbs:
    p = f"/tmp/dtb_{off}.dtb"
    with open(p, "wb") as f:
        f.write(k[off : off + sz])
    dts = subprocess.check_output(
        ["dtc", "-I", "dtb", "-O", "dts", p], stderr=subprocess.DEVNULL
    ).decode(errors="ignore")
    if "xiaomi,olive" in dts:
        olive_dtb = p
        break

assert olive_dtb, "xiaomi,olive DTB not found in zImage"
subprocess.check_call(["fdtoverlay", "-i", olive_dtb, "-o", out_dtb, dtbo_path])
subprocess.check_call(["fdtput", "-t", "u", out_dtb, "/", "qcom,board-id", "11", "8"])
print(f"Prepared {out_image_gz} and {out_dtb} from {olive_dtb}")
