#!/bin/bash
# lam75.sh : dung 2 jar ban 75 = jar ban 74 (chua doi dia chi) + Chien Truong Sinh Ton ve bang GPU (CtTai tai goi, nut Chay nhanh, nut Nhay, xoay quanh nguoi) ; so ban 75
export JAVA_TOOL_OPTIONS= _JAVA_OPTIONS=; A=/opt/gradle-8.14.3/lib/asm-tree-9.7.1.jar:/opt/gradle-8.14.3/lib/asm-9.7.1.jar
F=/tmp/hd/Scripts/avatar/farmfx; P=${P:-/tmp/b75/pt}; APP=${APP:-/tmp/b75/Avatar258.jar}; JAR=${JAR:-/tmp/b75/j/Avatar250-ban75.jar}; mkdir -p $P $(dirname $APP) $(dirname $JAR)
cp /tmp/b74/Avatar258.jar $APP; cp /tmp/b74/j/Avatar250-ban74.jar $JAR; (cd /tmp/t297/jar && zip -q -r $APP ct4 ct)
for d in s c1 c2 r1 r2; do mkdir -p $P/$d; find $P/$d -mindepth 1 -delete; done
j() { javac -nowarn "$@" 2>&1 | grep -v "^Picked\|^Note\|warning"; }
L="BanDo3D CtTai CtGame CtTran CtVe3 CtBo CtHud CtNv CtDon CtSanh CtLoa"; LA="$L"
cp $F/*.java $P/s/; S=""; for c in $LA; do S="$S $P/s/$c.java"; done
j --release 8 -g -cp $APP:/tmp/hd/native/lib/out:/tmp/b66/stubcls -d $P/c1 $S; for c in $LA; do [ -f $P/c1/$c.class ] || { echo "LOI BIEN DICH app ($c) - dung"; exit 1; }; done; (cd $P/c1 && zip -q -r $APP .)
sed "s#-cp /tmp/b66/goc.jar#-cp $APP:/tmp/b66/stubcls#" /tmp/b66/j/lam.sh > $P/lam_j.sh; chmod +x $P/lam_j.sh; $P/lam_j.sh $P/s $P/c2 $L 2>&1 | grep -v "PatchH2\|Exception\|^ *[0-9]\|Picked"; for c in $L; do [ -f $P/c2/$c.class ] || { echo "LOI BIEN DICH jar ($c) - dung"; exit 1; }; done; (cd $P/c2 && zip -q -r $JAR .)
javac -cp $A -d $P /tmp/hd/Scripts/avatar/Ban75.java 2>&1 | grep -v Picked
for k in 1 2; do J=$([ $k = 1 ] && echo $APP || echo $JAR); (cd $P/r$k && unzip -qo $J TpMo.class); java -cp $P:$A Ban75 $P/r$k/TpMo.class $P/r$k/TpMo.class 2>&1 | grep -v Picked; (cd $P/r$k && zip -q $J TpMo.class); done
(cd /tmp/t276/pt/kl && for J in $APP $JAR; do java -Xverify:all -cp . KiemLop $J /tmp/hd/native/lib/out/ 2>&1 | grep -v Picked | tail -2; done); ls -la $APP $JAR | awk '{print $5, $9}'
