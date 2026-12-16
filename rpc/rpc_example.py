from datetime import datetime, timezone

from common import Rpc, run


def main():
    rpc = Rpc()
    chain = rpc.getblockchaininfo()
    net = rpc.getnetworkinfo()
    tip = rpc.getblock(chain["bestblockhash"])

    print("stebejimo laikas:", datetime.now(timezone.utc).isoformat(timespec="seconds"))
    print("chain:", chain["chain"])
    print("blocks:", chain["blocks"])
    print("headers:", chain["headers"])
    print("initialblockdownload:", chain["initialblockdownload"])
    print("programos versija:", net["version"], net["subversion"])
    print("rysiu:", rpc.getconnectioncount())
    print("paskutinio bloko laikas:", datetime.fromtimestamp(tip["time"], timezone.utc).isoformat())


run(main)
