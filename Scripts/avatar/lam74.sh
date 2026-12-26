#!/bin/bash
# lam74.sh : dung 2 jar ban 74 = jar ban 73 (chua doi dia chi) + ThuVat (cham con vat nong trai -> Thu hoach) + [app HD] hinh net 6x, vat trang tri ve lai, HdTrangTri / HdVat / HdViTri / HdUi ; so ban 74
export JAVA_TOOL_OPTIONS= _JAVA_OPTIONS=; A=/opt/gradle-8.14.3/lib/asm-tree-9.7.1.jar:/opt/gradle-8.14.3/lib/asm-9.7.1.jar
F=/tmp/hd/Scripts/avatar/farmfx; P=${P:-/tmp/b74/pt}; APP=${APP:-/tmp/b74/Avatar258.jar}; JAR=${JAR:-/tmp/b74/j/Avatar250-ban74.jar}; mkdir -p $P $(dirname $APP) $(dirname $JAR)
cp /tmp/b73/Avatar258.jar $APP; cp /tmp/b73/j/Avatar250-ban73.jar $JAR; python3 /tmp/t296/dong74.py $APP
for d in s c1 c2 r1 r2; do mkdir -p $P/$d; find $P/$d -mindepth 1 -delete; done
j() { javac -nowarn "$@" 2>&1 | grep -v "^Picked\|^Note\|warning"; }
L="ThuVat"; LA="ThuVat HdTrangTri HdVat HdViTri HdUi"
cp $F/*.java $P/s/; S=""; for c in $LA; do S="$S $P/s/$c.java"; done
j --release 8 -g -cp $APP:/tmp/hd/native/lib/out:/tmp/b66/stubcls -d $P/c1 $S; for c in $LA; do [ -f $P/c1/$c.class ] || { echo "LOI BIEN DICH app ($c) - dung"; exit 1; }; done; (cd $P/c1 && zip -q -r $APP .)
sed "s#-cp /tmp/b66/goc.jar#-cp $APP:/tmp/b66/stubcls#" /tmp/b66/j/lam.sh > $P/lam_j.sh; chmod +x $P/lam_j.sh; $P/lam_j.sh $P/s $P/c2 $L 2>&1 | grep -v "PatchH2\|Exception\|^ *[0-9]\|Picked"; for c in $L; do [ -f $P/c2/$c.class ] || { echo "LOI BIEN DICH jar ($c) - dung"; exit 1; }; done; (cd $P/c2 && zip -q -r $JAR .)
javac -cp $A -d $P /tmp/hd/Scripts/avatar/PatchThuVat74.java /tmp/hd/Scripts/avatar/Ban74.java 2>&1 | grep -v Picked
for k in 1 2; do J=$([ $k = 1 ] && echo $APP || echo $JAR); (cd $P/r$k && unzip -qo $J go.class TpMo.class); java -cp $P:$A PatchThuVat74 $P/r$k/go.class $P/r$k/go.class 2>&1 | grep -v Picked; java -cp $P:$A Ban74 $P/r$k/TpMo.class $P/r$k/TpMo.class 2>&1 | grep -v Picked; (cd $P/r$k && zip -q $J go.class TpMo.class); done
(cd /tmp/t276/pt/kl && for J in $APP $JAR; do java -Xverify:all -cp . KiemLop $J /tmp/hd/native/lib/out/ 2>&1 | grep -v Picked | tail -2; done); ls -la $APP $JAR | awk '{print $5, $9}'
