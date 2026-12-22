#!/bin/bash
# lam_dt.sh : bien dich cac lop farmfx doi trong ban 66 cho ca 2 jar
export JAVA_TOOL_OPTIONS= _JAVA_OPTIONS=; cd /tmp/hd/Scripts/avatar/farmfx; L="NoiKhung TocDo AnhRong HdUi DauTruong SanhGame KeyTap"
F=""; for c in $L; do F="$F $c.java"; done
javac --release 8 -g -nowarn -cp /tmp/t276/pt/d1:/tmp/b66/goc.jar:/tmp/b66/cls:/tmp/hd/native/lib/out:/tmp/b66/stubcls -d /tmp/b66/cls $F 2>&1 | grep -v "Picked\|warning\|Note"
(cd /tmp/b66/cls && for c in $L; do zip -q /tmp/b66/Avatar258.jar $c.class $(ls $c\$*.class 2>/dev/null); done)
sed "s#-cp /tmp/b66/goc.jar#-cp /tmp/t276/pt/d2:/tmp/b66/stubcls:/tmp/b66/cls:/tmp/b66/goc.jar#" /tmp/b66/j/lam.sh > /tmp/b66/j/lam_c.sh; chmod +x /tmp/b66/j/lam_c.sh; rm -rf /tmp/t276/pt/e2; /tmp/b66/j/lam_c.sh /tmp/hd/Scripts/avatar/farmfx /tmp/t276/pt/e2 $L 2>&1 | grep -v "PatchH2\|Exception\|^ *[0-9]"
(cd /tmp/t276/pt/e2 && zip -q /tmp/b66/j/Avatar250-ban66.jar *.class); ls /tmp/t276/pt/e2 | tr '\n' ' '
