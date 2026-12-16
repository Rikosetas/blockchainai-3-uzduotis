import hashlib
import struct
from decimal import Decimal

from common import Rpc, lab, run, sat


def sha256d(data):
    return hashlib.sha256(hashlib.sha256(data).digest()).digest()


def header(block, nonce):
    return (
        struct.pack("<I", block["version"] & 0xFFFFFFFF)
        + bytes.fromhex(block["previousblockhash"])[::-1]
        + bytes.fromhex(block["merkleroot"])[::-1]
        + struct.pack("<I", block["time"])
        + struct.pack("<I", int(block["bits"], 16))
        + struct.pack("<I", nonce)
    )


def main():
    rpc = Rpc()
    block = rpc.getblock(lab()["labblock"], 2)

    print("blokas", block["hash"], "aukstis", block["height"], "transakciju", len(block["tx"]))
    total = 0
    for tx in block["tx"]:
        out = sum(sat(o["value"]) for o in tx["vout"])
        kind = "coinbase" if "coinbase" in tx["vin"][0] else "mokejimas"
        total += out
        print(f"  {tx['txid']}  {kind}  isvestys {out} sat")
    print(f"isvesciu suma: {total} sat = {Decimal(total) / 100_000_000} BTC")

    mine = header(block, block["nonce"])
    from_rpc = rpc.getblockheader(block["hash"], False)
    print("\nmano antraste (80 B):", mine.hex())
    print("getblockheader false:  ", from_rpc)
    print("baitai sutampa:", mine.hex() == from_rpc, "| ilgis:", len(mine))

    my_hash = sha256d(mine)[::-1].hex()
    print("SHA256d apverstas:", my_hash)
    print("RPC hash:         ", block["hash"])
    print("hash sutampa:", my_hash == block["hash"])
    print("nonce + 1 ->      ", sha256d(header(block, block["nonce"] + 1))[::-1].hex())


run(main)
