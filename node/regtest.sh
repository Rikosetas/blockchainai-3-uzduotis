#!/usr/bin/env bash
set -eo pipefail
bin="${BITCOIN_BIN:-/c/Users/Alex/bitcoin-core-32.1/bitcoin-32.1/bin}"
lab_dir="$(cygpath -w "$HOME/bitcoin-regtest-mif")"
out="$(dirname "$0")/results"
mkdir -p "$out"

rcli() { "$bin/bitcoin-cli.exe" -regtest -datadir="$lab_dir" "$@" | tr -d '\r'; }
save() { file=$1; shift; { echo "# $(date -u +%FT%TZ)  bitcoin-cli $*"; rcli "$@"; } > "$out/$file"; }

rcli -rpcwait getblockchaininfo > /dev/null
save 01-getblockchaininfo.txt getblockchaininfo
save 02-getnetworkinfo.txt getnetworkinfo
save 03-getconnectioncount.txt getconnectioncount

rcli -named createwallet wallet_name=MIF load_on_startup=true > /dev/null
rcli -named createwallet wallet_name=student load_on_startup=true > /dev/null
miner=$(rcli -rpcwallet=MIF getnewaddress mining bech32)
recipient=$(rcli -rpcwallet=student getnewaddress payment bech32)
rcli generatetoaddress 101 "$miner" > /dev/null
save 04-MIF-getbalances.txt -rpcwallet=MIF getbalances

rcli -rpcwallet=MIF listunspent > "$out/prevouts.json"
txid=$(rcli -rpcwallet=MIF -named sendtoaddress address="$recipient" amount=1 fee_rate=2)
save 05-mempool-pries.txt getmempoolinfo
save 06-student-pries.txt -rpcwallet=student gettransaction "$txid"

rcli generatetoaddress 1 "$miner" > /dev/null
labblock=$(rcli getbestblockhash)
save 07-mempool-po.txt getmempoolinfo
save 08-student-po.txt -rpcwallet=student gettransaction "$txid"
save 09-MIF-po.txt -rpcwallet=MIF gettransaction "$txid"

raw=$(rcli getrawtransaction "$txid" false "$labblock")
save 10-decoderawtransaction.txt decoderawtransaction "$raw"

echo "{\"txid\": \"$txid\", \"labblock\": \"$labblock\"}" > "$out/lab.json"
cat "$out/lab.json"
