#!/bin/bash
# lam76.sh : dung 2 jar ban 76 = jar ban 75 (chua doi dia chi) + Mo hop (MoHop, MhAm ; RuongHoi = the Ruong clan ; OAnh.veTo ; TuDong chuyen lenh 120-123) + 27 hinh mh_* + am thanh (chi app) ; so ban 76
export JAVA_TOOL_OPTIONS= _JAVA_OPTIONS=; A=/opt/gradle-8.14.3/lib/asm-tree-9.7.1.jar:/opt/gradle-8.14.3/lib/asm-9.7.1.jar
F=${F:-/tmp/hd/Scripts/avatar/farmfx}; BV=${BV:-/tmp/hd/Scripts/avatar/Ban76.java}; ANH=${ANH:-/tmp/hd/Scripts/avatar/tro76/anh}; AM=${AM:-/tmp/hd/Scripts/avatar/tro76/am}; P=${P:-/tmp/b76/pt}; APP=${APP:-/tmp/b76/Avatar258.jar}; JAR=${JAR:-/tmp/b76/j/Avatar250-ban76.jar}; mkdir -p $P $(dirname $APP) $(dirname $JAR)
cp /tmp/b75/Avatar258.jar $APP; cp /tmp/b75/j/Avatar250-ban75.jar $JAR
python3 /tmp/hd/Scripts/avatar/tro69/dong_anh.py $ANH --app $APP --jar $JAR; mkdir -p $P/am/tro; cp $AM/mh_*.wav $P/am/tro/; (cd $P/am && zip -q -r $APP tro)
for d in s c1 c2 r1 r2; do mkdir -p $P/$d; find $P/$d -mindepth 1 -delete; done
j() { javac -nowarn "$@" 2>&1 | grep -v "^Picked\|^Note\|warning"; }
L="MoHop MhAm MhTren RuongHoi KeyTap OAnh TuDong DauTruong"; LA="$L HdUi KhungDong"
cp $F/*.java $P/s/; S=""; for c in $LA; do S="$S $P/s/$c.java"; done
j --release 8 -encoding UTF-8 -g -cp $APP:/tmp/hd/native/lib/out:/tmp/b66/stubcls -d $P/c1 $S; for c in $LA; do [ -f $P/c1/$c.class ] || { echo "LOI BIEN DICH app ($c) - dung"; exit 1; }; done; (cd $P/c1 && zip -q -r $APP .)
sed "s#-cp /tmp/b66/goc.jar#-encoding UTF-8 -cp $APP:/tmp/b66/stubcls#" /tmp/b66/j/lam.sh > $P/lam_j.sh; chmod +x $P/lam_j.sh; $P/lam_j.sh $P/s $P/c2 $L 2>&1 | grep -v "PatchH2\|Exception\|^ *[0-9]\|Picked"; for c in $L; do [ -f $P/c2/$c.class ] || { echo "LOI BIEN DICH jar ($c) - dung"; exit 1; }; done; (cd $P/c2 && zip -q -r $JAR .)
javac -cp $A -d $P $BV 2>&1 | grep -v Picked
for k in 1 2; do J=$([ $k = 1 ] && echo $APP || echo $JAR); (cd $P/r$k && unzip -qo $J TpMo.class ae.class); for c in TpMo ae; do java -cp $P:$A Ban76 $P/r$k/$c.class $P/r$k/$c.class 2>&1 | grep -v Picked; done; (cd $P/r$k && zip -q $J TpMo.class ae.class); done
(cd /tmp/t276/pt/kl && for J in $APP $JAR; do java -Xverify:all -cp . KiemLop $J /tmp/hd/native/lib/out/ 2>&1 | grep -v Picked | tail -2; done); ls -la $APP $JAR | awk '{print $5, $9}'
