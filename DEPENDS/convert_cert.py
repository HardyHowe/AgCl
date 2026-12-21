# convert_cert.py
import sys
input_file = "cacert.pem"
output_file = "cacert_data.h"
with open(input_file, "rb") as f:
    data = f.read()
with open(output_file, "w") as f:
    f.write("unsigned char cacert_pem[] = {\n")
    for i, byte in enumerate(data):
        if i % 12 == 0:
            f.write("  ")
        f.write(f"0x{byte:02x}, ")
        if (i + 1) % 12 == 0:
            f.write("\n")
    f.write("\n};\n")
    f.write(f"unsigned int cacert_pem_len = {len(data)};\n")
