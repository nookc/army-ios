#!/bin/bash
# lam71.sh : dung 2 jar ban 71 tu jar ban 66 (goc) + ma nguon farmfx + anh /tmp/t277/anh/*
#   /tmp/b71/Avatar258.jar (app) , /tmp/b71/j/Avatar250-ban71.jar (may Java)
export JAVA_TOOL_OPTIONS= _JAVA_OPTIONS=; A=/opt/gradle-8.14.3/lib/asm-tree-9.7.1.jar:/opt/gradle-8.14.3/lib/asm-9.7.1.jar
F=/tmp/hd/Scripts/avatar/farmfx; P=${P:-/tmp/t284/pt}; APP=${APP:-/tmp/b71/Avatar258.jar}; JAR=${JAR:-/tmp/b71/j/Avatar250-ban71.jar}; mkdir -p $P
cp /tmp/b69/Avatar258_goc.jar $APP; cp /tmp/b69/j/goc.jar $JAR
j() { javac -nowarn "$@" 2>&1 | grep -v "^Picked\|^Note\|warning"; }
rm -rf $P/*; mkdir -p $P/{s1,s2,r1,r2,ap,src}
# 1) va ae, kn (tro moi), TpMo (so ban 71)
j -cp $A -d $P/ap /tmp/hd/Scripts/avatar/PatchTro67.java /tmp/hd/Scripts/avatar/Ban71.java /tmp/hd/Scripts/avatar/PatchSanh70.java /tmp/hd/Scripts/avatar/PatchThuoc69.java /tmp/hd/Scripts/avatar/PatchCuoc69.java /tmp/hd/Scripts/avatar/PatchRuong71.java /tmp/hd/Scripts/avatar/PatchHoSo71.java
for k in 1 2; do J=$([ $k = 1 ] && echo $APP || echo $JAR); (cd $P/s$k && unzip -qo $J ae.class kn.class gw.class kx.class dh.class jy.class jp.class TpMo.class); java -cp $P/ap:$A PatchTro67 $P/s$k $P/r$k 2>/dev/null >/dev/null || echo "LOI va $k"; java -cp $P/ap:$A Ban71 $P/s$k/TpMo.class $P/r$k/TpMo.class 2>/dev/null >/dev/null || echo "LOI so ban $k"; (cd $P/s$k && unzip -qo $J go.class); java -cp $P/ap:$A PatchThuoc69 $P/s$k/go.class $P/r$k/go.class 2>/dev/null >/dev/null || echo "LOI va thuoc bo $k"; java -cp $P/ap:$A PatchCuoc69 $P/r$k/kx.class $P/r$k/kx.class 2>/dev/null >/dev/null || echo "LOI va o cuoc $k"; java -cp $P/ap:$A PatchSanh70 $P/r$k/jy.class $P/s$k/jp.class $P/r$k 2>/dev/null >/dev/null || echo "LOI va sanh / danh sach ban $k"; (cd $P/s$k && unzip -qo $J fz.class); java -cp $P/ap:$A PatchRuong71 $P/s$k/fz.class $P/r$k/fz.class 2>/dev/null >/dev/null || echo "LOI va chu ruong do $k"; (cd $P/s$k && unzip -qo $J fj.class); java -cp $P/ap:$A PatchHoSo71 $P/s$k/fj.class $P/r$k/fj.class 2>/dev/null >/dev/null || echo "LOI va xem thong tin $k"; done
(cd $P/r1 && zip -q $APP *.class); (cd $P/r2 && zip -q $JAR *.class)
# 2) lop farmfx: chung + tro moi (Pk*, Bm*, Dx* = lop phu cua Poker, Bai Mau, Dua Xe)
cp $F/*.java $P/src/; cp /tmp/hd/Scripts/avatar/KbHook.java $P/src/
L="AnhRong ThuMuot PetFx KhoO SanhGame TuDong HdUi KeyTap KbHook NoiKhung TocDo XuongThu $(cd $F && ls KhungBan.java KbLuat.java VeBan.java PokerBan.java MauBan.java XeBan.java BaCayBan.java T3*.java Pk*.java Bm*.java Dx*.java 2>/dev/null | sed 's/\.java//')"
S=""; for c in $L; do S="$S $P/src/$c.java"; done
mkdir -p $P/c1 && j --release 8 -g -cp $APP:/tmp/hd/native/lib/out:/tmp/b66/stubcls -d $P/c1 $S; for c in $L; do [ -f $P/c1/$c.class ] || { echo "LOI BIEN DICH app ($c) - dung"; exit 1; }; done; (cd $P/c1 && zip -q -r $APP .)
sed "s#-cp /tmp/b66/goc.jar#-cp $APP:/tmp/b66/stubcls#" /tmp/b66/j/lam.sh > $P/lam_j.sh; chmod +x $P/lam_j.sh; mkdir -p $P/c2; $P/lam_j.sh $P/src $P/c2 $L 2>&1 | grep -v "PatchH2\|Exception\|^ *[0-9]\|Picked"; for c in $L; do [ -f $P/c2/$c.class ] || { echo "LOI BIEN DICH jar ($c) - dung"; exit 1; }; done; (cd $P/c2 && zip -q -r $JAR .)
# 3) anh
D=$(ls -d /tmp/t277/anh/*/ 2>/dev/null | grep -v "/anh/ph/"); [ -n "$D" ] && python3 /tmp/t277/dong_anh.py $D --app $APP --jar $JAR
# 3b) chu HOA co dau (Ô Ấ Ư ...) cho ban app
python3 /tmp/t277/chu/chu_hoa.py $APP | tail -1
# 3c) nen lai PNG khong mat net (app qua 100 MB la GitHub / Cloudflare tu choi)
[ -n "$KHONGNEN" ] || nice -n 5 python3 /tmp/t284/nen_png.py $APP $JAR
# 4) kiem
(cd /tmp/t276/pt/kl && for J in $APP $JAR; do java -Xverify:all -cp . KiemLop $J /tmp/hd/native/lib/out/ 2>&1 | grep -v Picked | tail -2; done); ls -la $APP $JAR | awk '{print $5, $9}'
