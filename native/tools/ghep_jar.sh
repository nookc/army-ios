#!/bin/bash
# ghep_jar.sh : ghep Bundled/Avatar258.jar voi cac goi hinh Bundled/hinh-*.zip (GitHub khong nhan tep tren 100 MB nen hinh net cua ban 74 de rieng)
# -> native/build/ghep/Avatar258.jar ; in ra duong dan jar dung de build. Khong co goi hinh thi dung thang jar goc.
set -euo pipefail
N=$(cd "$(dirname "$0")/.." && pwd); R=$(cd "$N/.." && pwd); J=$R/Bundled/Avatar258.jar
ls "$R"/Bundled/hinh-*.zip >/dev/null 2>&1 || { echo "$J"; exit 0; }
O=$N/build/ghep; mkdir -p "$O"
python3 - "$J" "$O/Avatar258.jar" "$R"/Bundled/hinh-*.zip >&2 <<'P'
import sys, zipfile
j, o, goi = sys.argv[1], sys.argv[2], [zipfile.ZipFile(p) for p in sys.argv[3:]]
moi = {}
for z in goi:
    for i in z.infolist(): moi[i.filename] = (z, i)
with zipfile.ZipFile(j) as z, zipfile.ZipFile(o, 'w') as r:
    for i in z.infolist():
        if i.filename not in moi: r.writestr(i, z.read(i))
    for t in sorted(moi): a, i = moi[t]; r.writestr(i, a.read(i))
print('ghep', len(moi), 'tep hinh vao jar', file=sys.stderr)
P
echo "$O/Avatar258.jar"
