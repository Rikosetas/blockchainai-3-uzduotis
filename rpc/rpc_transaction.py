import json
import math
from decimal import Decimal
from pathlib import Path

from bitcoin.core import CTransaction, x

from common import RESULTS, Rpc, lab, run, sat

LEGACY = Path(__file__).parent / "data" / "legacy-0627052b.hex"


def sizes(raw_hex):
    tx = CTransaction.deserialize(x(raw_hex))
    total = len(x(raw_hex))
    base = len(tx.serialize({"include_witness": False}))
    weight = 3 * base + total
    return base, total, weight, math.ceil(weight / 4)


def describe(rpc, raw_hex, title):
    tx = rpc.decoderawtransaction(raw_hex)
    base, total, weight, vsize = sizes(raw_hex)
    print(f"\n{title}")
    print("  txid:", tx["txid"])
    print("  hash (wtxid):", tx["hash"])
    print(f"  size {tx['size']}, vsize {tx['vsize']}, weight {tx['weight']}")
    print(f"  base_size {base}, total_size {total}: weight = 3*{base}+{total} = {weight}, vsize = ceil({weight}/4) = {vsize}")
    print("  sutampa su RPC:", weight == tx["weight"] and vsize == tx["vsize"] and total == tx["size"])
    for i, vin in enumerate(tx["vin"]):
        print(f"  ivestis {i}: scriptSig {len(vin['scriptSig']['hex']) // 2} B, txinwitness {len(vin.get('txinwitness', []))} elem.")


def main():
    rpc = Rpc()
    info = lab()
    tx = rpc.getrawtransaction(info["txid"], 1, info["labblock"])
    prevouts = json.loads((RESULTS / "prevouts.json").read_text(), parse_float=Decimal)
    known = {(p["txid"], p["vout"]): p["amount"] for p in prevouts}

    print("mokejimas", tx["txid"], "bloke", tx["blockhash"])
    spent = 0
    for vin in tx["vin"]:
        amount = sat(known[(vin["txid"], vin["vout"])])
        spent += amount
        print(f"  ivestis {vin['txid']}:{vin['vout']} = {amount} sat (is prevouts.json)")

    created = 0
    for out in tx["vout"]:
        script = out["scriptPubKey"]
        created += sat(out["value"])
        print(f"  isvestis n={out['n']}: {sat(out['value'])} sat, {script['type']}, {script.get('address', 'adreso nera')}")

    fee = spent - created
    wallet_fee = abs(sat(Rpc("MIF").gettransaction(info["txid"])["fee"]))
    print(f"\nmokestis = {spent} - {created} = {fee} sat")
    print(f"MIF gettransaction fee = {wallet_fee} sat, sutampa: {fee == wallet_fee}")
    print(f"tarifas = {fee} / {tx['vsize']} vB = {fee / tx['vsize']:.2f} sat/vB")

    describe(rpc, tx["hex"], "SegWit: mano regtest mokejimas")
    describe(rpc, LEGACY.read_text().strip(), "Legacy: paskaitos mainnet transakcija 0627052b...")


run(main)
