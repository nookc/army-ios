#!/bin/bash
# lam86.sh : dung 2 jar ban 86 = jar ban 85 (chua doi dia chi) + cay to ve moi (CayTo), nen tinh ; bo ten, logo, duong dan cua hang cu ; hinh net moi ; so ban 86
export JAVA_TOOL_OPTIONS= _JAVA_OPTIONS=; A=/opt/gradle-8.14.3/lib/asm-tree-9.7.1.jar:/opt/gradle-8.14.3/lib/asm-9.7.1.jar
F=${F:-/tmp/t316/f86}; BV=${BV:-/tmp/b86/Ban86.java}; P=${P:-/tmp/b86/pt}; APP=${APP:-/tmp/b86/Avatar258.jar}; JAR=${JAR:-/tmp/b86/j/Avatar250-ban86.jar}; RA=${RA:-/tmp/t316/ra}; mkdir -p $P $(dirname $APP) $(dirname $JAR)
cp /tmp/b85/Avatar258.jar $APP; cp /tmp/b85/j/Avatar250-ban85.jar $JAR
for d in s c1 c2 r1 r2; do mkdir -p $P/$d; find $P/$d -mindepth 1 -delete; done
j() { javac -nowarn "$@" 2>&1 | grep -v "^Picked\|^Note\|warning"; }
javac -cp $A -d $P $BV 2>&1 | grep -v Picked
L=$(cd $F && ls *.java | sed 's/\.java//' | tr '\n' ' '); echo "lop sua: $L"; cp $F/*.java $P/s/; S=""; for c in $L; do S="$S $P/s/$c.java"; done
j --release 8 -encoding UTF-8 -g -cp $APP:/tmp/hd/native/lib/out:/tmp/b66/stubcls -d $P/c1 $S; for c in $L; do [ -f $P/c1/$c.class ] || { echo "LOI BIEN DICH app ($c) - dung"; exit 1; }; done; (cd $P/c1 && zip -q -r $APP .)
sed "s#-cp /tmp/b66/goc.jar#-encoding UTF-8 -cp $JAR:$APP:/tmp/b66/stubcls#" /tmp/b66/j/lam.sh > $P/lam_j.sh; chmod +x $P/lam_j.sh; LJ=$(for c in $L; do case $c in HdTrangTri|HdViTri) ;; *) echo -n "$c ";; esac; done); $P/lam_j.sh $P/s $P/c2 $LJ 2>&1 | grep -v "PatchH2\|Exception\|^ *[0-9]\|Picked"; for c in $LJ; do [ -f $P/c2/$c.class ] || { echo "LOI BIEN DICH jar ($c) - dung"; exit 1; }; done; (cd $P/c2 && zip -q -r $JAR .)
for k in 1 2; do J=$([ $k = 1 ] && echo $APP || echo $JAR); (cd $P/r$k && unzip -qo $J TpMo.class cc.class es.class main/GameMidlet.class META-INF/MANIFEST.MF); for c in TpMo cc es main/GameMidlet; do java -cp $P:$A Ban86 $P/r$k/$c.class $P/r$k/$c.class 2>&1 | grep -v Picked; done; sed -i 's/^MIDlet-Vendor: .*/MIDlet-Vendor: Avatar 250\r/' $P/r$k/META-INF/MANIFEST.MF; mkdir -p $P/r$k/normal/data; cp $RA/lg.png $P/r$k/normal/lg.png; cp $RA/nor/data/{h0,h1,data} $P/r$k/normal/data/; cp $RA/nor/bg.av $RA/nor/home.av $RA/nor/cay??.png $P/r$k/normal/; (cd $P/r$k && zip -q $J TpMo.class cc.class es.class main/GameMidlet.class META-INF/MANIFEST.MF && zip -q -r $J normal); done
python3 /tmp/b86/hinh86.py $APP $RA
(cd /tmp/t276/pt/kl && for J in $APP $JAR; do java -Xverify:all -cp . KiemLop $J /tmp/hd/native/lib/out/ 2>&1 | grep -v Picked | tail -3; done); ls -la $APP $JAR | awk '{print $5, $9}'
