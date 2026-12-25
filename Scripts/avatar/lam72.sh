#!/bin/bash
# lam72.sh : dung 2 jar ban 72 = jar ban 71 (chua doi dia chi) + lop moi (Ct*, BanDo3D) + TuDong, DauTruong + goi 3D, hinh, tieng
export JAVA_TOOL_OPTIONS= _JAVA_OPTIONS=; A=/opt/gradle-8.14.3/lib/asm-tree-9.7.1.jar:/opt/gradle-8.14.3/lib/asm-9.7.1.jar
F=/tmp/hd/Scripts/avatar/farmfx; P=${P:-/tmp/b72/pt}; APP=${APP:-/tmp/b72/Avatar258.jar}; JAR=${JAR:-/tmp/b72/j/Avatar250-ban72.jar}; mkdir -p $P $(dirname $APP) $(dirname $JAR)
[ -n "$NHANH" ] || { cp /tmp/b71/Avatar258.jar $APP; cp /tmp/b71/j/Avatar250-ban71.jar $JAR; }
rm -rf $P/s $P/c1 $P/c2 $P/r; mkdir -p $P/s $P/c1 $P/c2 $P/r/ct $P/r/ct4 $P/r1 $P/r2
j() { javac -nowarn "$@" 2>&1 | grep -v "^Picked\|^Note\|warning"; }
L="TuDong DauTruong AnhRong ThuMuot KeyTap HdUi NgoiNgang KhungBan PokerBan PkCho PkCanh PkTin PkVe PkNen PkBay BaCayBan T3Cho T3Canh T3Tin T3Ve T3Nen $(cd $F && ls Ct*.java BanDo3D.java | sed 's/\.java//')"
cp $F/*.java $P/s/; S=""; for c in $L; do S="$S $P/s/$c.java"; done
j --release 8 -g -cp $APP:/tmp/hd/native/lib/out:/tmp/b66/stubcls -d $P/c1 $S; for c in $L; do [ -f $P/c1/$c.class ] || { echo "LOI BIEN DICH app ($c) - dung"; exit 1; }; done; (cd $P/c1 && zip -q -r $APP .)
sed "s#-cp /tmp/b66/goc.jar#-cp $APP:/tmp/b66/stubcls#" /tmp/b66/j/lam.sh > $P/lam_j.sh; chmod +x $P/lam_j.sh; $P/lam_j.sh $P/s $P/c2 $L 2>&1 | grep -v "PatchH2\|Exception\|^ *[0-9]\|Picked"; for c in $L; do [ -f $P/c2/$c.class ] || { echo "LOI BIEN DICH jar ($c) - dung"; exit 1; }; done; (cd $P/c2 && zip -q -r $JAR .)
javac -cp $A -d $P /tmp/hd/Scripts/avatar/PatchHoSo72.java /tmp/hd/Scripts/avatar/PatchBay72.java 2>&1 | grep -v Picked
for k in 1 2; do J=$([ $k = 1 ] && echo $APP || echo $JAR); for c in fj fz e dp; do (cd $P/r$k && unzip -qo $J $c.class); java -cp $P:$A PatchHoSo72 $P/r$k/$c.class $P/r$k/$c.class 2>&1 | grep -v Picked; (cd $P/r$k && zip -q $J $c.class); done; (cd $P/r$k && unzip -qo $J jp.class); java -cp $P:$A PatchBay72 $P/r$k/jp.class $P/r$k/jp.class 2>&1 | grep -v Picked; (cd $P/r$k && zip -q $J jp.class); done
[ -n "$NHANH" ] && exit 0
# so ban 72
javac -cp $A -d $P /tmp/hd/Scripts/avatar/Ban72.java 2>&1 | grep -v Picked
for k in 1 2; do J=$([ $k = 1 ] && echo $APP || echo $JAR); (cd $P/r$k && unzip -qo $J TpMo.class); java -cp $P:$A Ban72 $P/r$k/TpMo.class $P/r$k/TpMo.class 2>&1 | grep -v Picked; (cd $P/r$k && zip -q $J TpMo.class); done
# tai nguyen
python3 /tmp/ct/py/dong_app.py $APP $JAR
(cd /tmp/t276/pt/kl && for J in $APP $JAR; do java -Xverify:all -cp . KiemLop $J /tmp/hd/native/lib/out/ 2>&1 | grep -v Picked | tail -2; done); ls -la $APP $JAR | awk '{print $5, $9}'
