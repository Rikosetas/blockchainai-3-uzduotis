import base64
import json
import sys
import urllib.error
import urllib.request
from decimal import Decimal
from pathlib import Path

LAB_DIR = Path.home() / "bitcoin-regtest-mif"
RESULTS = Path(__file__).parent.parent / "node" / "results"


class RpcError(Exception):
    pass


class Rpc:
    def __init__(self, wallet=None):
        cookie = (LAB_DIR / "regtest" / ".cookie").read_text().strip()
        self.auth = "Basic " + base64.b64encode(cookie.encode()).decode()
        self.url = "http://127.0.0.1:18443" + (f"/wallet/{wallet}" if wallet else "")

    def __getattr__(self, method):
        return lambda *params: self.call(method, *params)

    def call(self, method, *params):
        body = json.dumps({"jsonrpc": "1.0", "id": 1, "method": method, "params": list(params)}).encode()
        request = urllib.request.Request(self.url, body, {"Authorization": self.auth, "Content-Type": "application/json"})
        try:
            response = urllib.request.urlopen(request, timeout=30)
        except urllib.error.HTTPError as e:
            if e.code == 401:
                raise RpcError("neteisingas .cookie (ar tas pats katalogas ir vartotojas?)")
            response = e
        answer = json.loads(response.read(), parse_float=Decimal)
        if answer["error"]:
            raise RpcError(f"{method}: {answer['error']['message']}")
        return answer["result"]


def lab():
    return json.loads((RESULTS / "lab.json").read_text())


def sat(btc):
    return int(Decimal(btc) * 100_000_000)


def run(main):
    try:
        main()
    except urllib.error.URLError as e:
        sys.exit(f"Mazgas nepasiekiamas 127.0.0.1:18443 ({e.reason}). Ar paleistas bitcoind -regtest?")
    except TimeoutError:
        sys.exit("Mazgas neatsake per 30 s.")
    except RpcError as e:
        sys.exit(f"RPC klaida: {e}")
    except FileNotFoundError as e:
        sys.exit(f"Truksta failo {e.filename}. Paleisk mazga ir node/regtest.sh.")
    except KeyError as e:
        sys.exit(f"Atsakyme truksta duomenu: {e}")
