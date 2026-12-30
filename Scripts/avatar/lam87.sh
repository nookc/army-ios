#!/bin/bash
# lam87.sh : dung 2 jar ban 87 = jar ban 86 (chua doi dia chi) + thu cuoi hien ngay khi co khung dau (ThuBay) ; so ban 87. Hinh gon (gon.c, Image.java) nam o runtime cua app
export JAVA_TOOL_OPTIONS= _JAVA_OPTIONS=; A=/opt/gradle-8.14.3/lib/asm-tree-9.7.1.jar:/opt/gradle-8.14.3/lib/asm-9.7.1.jar; P=/tmp/b87/pt; F=${F:-/tmp/t318/n87/f87}; APP=/tmp/b87/Avatar258.jar; JAR=/tmp/b87/j/Avatar250-ban87.jar
cp /tmp/b86/Avatar258.jar $APP; cp /tmp/b86/ra/Avatar250-ban86.jar $JAR; for d in s c1 c2 r1 r2; do mkdir -p $P/$d; find $P/$d -mindepth 1 -delete; done
javac -cp $A -d $P /tmp/b87/Ban87.java 2>&1 | grep -v Picked
j() { javac -nowarn "$@" 2>&1 | grep -v "^Picked\|^Note\|warning"; }
L=$(cd $F && ls *.java | sed 's/\.java//' | tr '\n' ' '); echo "lop sua: $L"; cp $F/*.java $P/s/; S=""; for c in $L; do S="$S $P/s/$c.java"; done
j --release 8 -encoding UTF-8 -g -cp $APP:/tmp/hd/native/lib/out:/tmp/b66/stubcls -d $P/c1 $S; for c in $L; do [ -f $P/c1/$c.class ] || { echo "LOI BIEN DICH app ($c) - dung"; exit 1; }; done; (cd $P/c1 && zip -q -r $APP .)
sed "s#-cp /tmp/b66/goc.jar#-encoding UTF-8 -cp $JAR:$APP:/tmp/b66/stubcls#" /tmp/b66/j/lam.sh > $P/lam_j.sh; chmod +x $P/lam_j.sh; $P/lam_j.sh $P/s $P/c2 $L 2>&1 | grep -v "PatchH2\|Exception\|^ *[0-9]\|Picked"; for c in $L; do [ -f $P/c2/$c.class ] || { echo "LOI BIEN DICH jar ($c) - dung"; exit 1; }; done; (cd $P/c2 && zip -q -r $JAR .)
for k in 1 2; do J=$([ $k = 1 ] && echo $APP || echo $JAR); (cd $P/r$k && unzip -qo $J TpMo.class); java -cp $P:$A Ban87 $P/r$k/TpMo.class $P/r$k/TpMo.class 2>&1 | grep -v Picked; (cd $P/r$k && zip -q $J TpMo.class); done
(cd /tmp/t276/pt/kl && for J in $APP $JAR; do java -Xverify:all -cp . KiemLop $J /tmp/t318/n87/lib/out/ 2>&1 | grep -v Picked | tail -2; done); ls -la $APP $JAR | awk '{print $5, $9}'
