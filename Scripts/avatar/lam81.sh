#!/bin/bash
# lam81.sh : dung 2 jar ban 81 = jar ban 80 (chua doi dia chi) + cac lop Chien Truong Sinh Ton sua o lan 310 ; so ban 81
export JAVA_TOOL_OPTIONS= _JAVA_OPTIONS=; A=/opt/gradle-8.14.3/lib/asm-tree-9.7.1.jar:/opt/gradle-8.14.3/lib/asm-9.7.1.jar
F=${F:-/tmp/t310/f81}; BV=${BV:-/tmp/b81/Ban81.java}; P=${P:-/tmp/b81/pt}; APP=${APP:-/tmp/b81/Avatar258.jar}; JAR=${JAR:-/tmp/b81/j/Avatar250-ban81.jar}; mkdir -p $P $(dirname $APP) $(dirname $JAR)
cp /tmp/b80/Avatar258.jar $APP; cp /tmp/b80/j/Avatar250-ban80.jar $JAR
# hinh man tai, bieu tuong boss / sung, mo hinh boss moi (chi app)
(cd /tmp/b81/tam && zip -q -9 $APP ct/nv.bin && zip -q -0 $APP ct4/*.png)
for d in s c1 c2 r1 r2; do mkdir -p $P/$d; find $P/$d -mindepth 1 -delete; done
j() { javac -nowarn "$@" 2>&1 | grep -v "^Picked\|^Note\|warning"; }
javac -cp $A -d $P $BV 2>&1 | grep -v Picked
for k in 1 2; do J=$([ $k = 1 ] && echo $APP || echo $JAR); (cd $P/r$k && unzip -qo $J TpMo.class); java -cp $P:$A Ban81 $P/r$k/TpMo.class $P/r$k/TpMo.class 2>&1 | grep -v Picked; (cd $P/r$k && zip -q $J TpMo.class); done
L=$(cd $F && ls *.java | sed 's/\.java//' | tr '\n' ' '); echo "lop sua: $L"; cp $F/*.java $P/s/; S=""; for c in $L; do S="$S $P/s/$c.java"; done
j --release 8 -encoding UTF-8 -g -cp $APP:/tmp/hd/native/lib/out:/tmp/b66/stubcls -d $P/c1 $S; for c in $L; do [ -f $P/c1/$c.class ] || { echo "LOI BIEN DICH app ($c) - dung"; exit 1; }; done; (cd $P/c1 && zip -q -r $APP .)
sed "s#-cp /tmp/b66/goc.jar#-encoding UTF-8 -cp $JAR:$APP:/tmp/b66/stubcls#" /tmp/b66/j/lam.sh > $P/lam_j.sh; chmod +x $P/lam_j.sh; $P/lam_j.sh $P/s $P/c2 $L 2>&1 | grep -v "PatchH2\|Exception\|^ *[0-9]\|Picked"; for c in $L; do [ -f $P/c2/$c.class ] || { echo "LOI BIEN DICH jar ($c) - dung"; exit 1; }; done; (cd $P/c2 && zip -q -r $JAR .)
(cd /tmp/t276/pt/kl && for J in $APP $JAR; do java -Xverify:all -cp . KiemLop $J /tmp/hd/native/lib/out/ 2>&1 | grep -v Picked | tail -3; done); ls -la $APP $JAR | awk '{print $5, $9}'
