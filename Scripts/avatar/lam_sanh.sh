#!/bin/bash
# lam_sanh.sh : bien dich SanhGame + va jy, jp cho ca 2 jar
export JAVA_TOOL_OPTIONS= _JAVA_OPTIONS=; A=/opt/gradle-8.14.3/lib/asm-tree-9.7.1.jar:/opt/gradle-8.14.3/lib/asm-9.7.1.jar
cd /tmp/t276/pt && cp /tmp/hd/Scripts/avatar/PatchSanh66.java . && javac -nowarn -cp $A:. PatchSanh66.java 2>&1 | grep -v "Picked"; rm -rf s1 s2 r1 r2; mkdir -p s1 s2 r1 r2
javac --release 8 -g -nowarn -cp /tmp/b66/goc.jar:/tmp/b66/cls:/tmp/hd/native/lib/out -d /tmp/b66/cls /tmp/hd/Scripts/avatar/farmfx/SanhGame.java 2>&1 | grep -v "Picked\|warning\|Note"
(cd s1 && unzip -qo /tmp/b66/Avatar258_truoc-sanh.jar jy.class jp.class); (cd s2 && unzip -qo /tmp/b66/j/Avatar250-ban66_truoc-sanh.jar jy.class jp.class)
java -cp $A:. PatchSanh66 s1 r1 2>&1 | grep -v Picked; java -cp $A:. PatchSanh66 s2 r2 2>&1 | grep -v Picked
cp /tmp/b66/cls/SanhGame.class r1/; /tmp/b66/j/lam.sh /tmp/hd/Scripts/avatar/farmfx r2 SanhGame 2>&1 | grep -v "PatchH2\|Exception"
(cd r1 && zip -q /tmp/b66/Avatar258.jar *.class); (cd r2 && zip -q /tmp/b66/j/Avatar250-ban66.jar *.class); ls r1 r2 | tr '\n' ' '
