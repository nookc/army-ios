#!/bin/bash
# lam73.sh : dung 2 jar ban 73 = jar ban 72 (chua doi dia chi) + TenIcon (chu V / sao dong), T3Cho + BaCayBan (To 3 Cay man ngang thap) ; va hn (bieu tuong sau ten), TpMo (so ban)
export JAVA_TOOL_OPTIONS= _JAVA_OPTIONS=; A=/opt/gradle-8.14.3/lib/asm-tree-9.7.1.jar:/opt/gradle-8.14.3/lib/asm-9.7.1.jar
F=/tmp/hd/Scripts/avatar/farmfx; P=${P:-/tmp/b73/pt}; APP=${APP:-/tmp/b73/Avatar258.jar}; JAR=${JAR:-/tmp/b73/j/Avatar250-ban73.jar}; mkdir -p $P $(dirname $APP) $(dirname $JAR)
cp /tmp/b72/Avatar258.jar $APP; cp /tmp/b72/j/Avatar250-ban72.jar $JAR
rm -rf $P/s $P/c1 $P/c2 $P/r1 $P/r2; mkdir -p $P/s $P/c1 $P/c2 $P/r1 $P/r2
j() { javac -nowarn "$@" 2>&1 | grep -v "^Picked\|^Note\|warning"; }
L="TenIcon T3Cho BaCayBan"
cp $F/*.java $P/s/; S=""; for c in $L; do S="$S $P/s/$c.java"; done
j --release 8 -g -cp $APP:/tmp/hd/native/lib/out:/tmp/b66/stubcls -d $P/c1 $S; for c in $L; do [ -f $P/c1/$c.class ] || { echo "LOI BIEN DICH app ($c) - dung"; exit 1; }; done; (cd $P/c1 && zip -q -r $APP .)
sed "s#-cp /tmp/b66/goc.jar#-cp $APP:/tmp/b66/stubcls#" /tmp/b66/j/lam.sh > $P/lam_j.sh; chmod +x $P/lam_j.sh; $P/lam_j.sh $P/s $P/c2 $L 2>&1 | grep -v "PatchH2\|Exception\|^ *[0-9]\|Picked"; for c in $L; do [ -f $P/c2/$c.class ] || { echo "LOI BIEN DICH jar ($c) - dung"; exit 1; }; done; (cd $P/c2 && zip -q -r $JAR .)
javac -cp $A -d $P /tmp/hd/Scripts/avatar/PatchTen73.java /tmp/hd/Scripts/avatar/Ban73.java 2>&1 | grep -v Picked
for k in 1 2; do J=$([ $k = 1 ] && echo $APP || echo $JAR); (cd $P/r$k && unzip -qo $J hn.class TpMo.class); java -cp $P:$A PatchTen73 $P/r$k/hn.class $P/r$k/hn.class 2>&1 | grep -v Picked; java -cp $P:$A Ban73 $P/r$k/TpMo.class $P/r$k/TpMo.class 2>&1 | grep -v Picked; (cd $P/r$k && zip -q $J hn.class TpMo.class); done
(cd /tmp/t276/pt/kl && for J in $APP $JAR; do java -Xverify:all -cp . KiemLop $J /tmp/hd/native/lib/out/ 2>&1 | grep -v Picked | tail -2; done); ls -la $APP $JAR | awk '{print $5, $9}'
