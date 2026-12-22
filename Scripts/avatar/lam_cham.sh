#!/bin/bash
# lam_cham.sh : hang doi cham cho ca 2 jar (main/a + KeyTap)
export JAVA_TOOL_OPTIONS= _JAVA_OPTIONS=; A=/opt/gradle-8.14.3/lib/asm-tree-9.7.1.jar:/opt/gradle-8.14.3/lib/asm-9.7.1.jar
cd /tmp/t276/pt && cp /tmp/hd/Scripts/avatar/PatchCham66.java . && javac -nowarn -cp $A:. PatchCham66.java 2>&1 | grep -v "Picked"; rm -rf c1 c2 d1 d2; mkdir -p c1 c2 d1 d2
(cd c1 && unzip -qo /tmp/b66/Avatar258_truoc-sanh.jar main/a.class); (cd c2 && unzip -qo /tmp/b66/j/Avatar250-ban66_truoc-sanh.jar main/a.class)
java -cp $A:. PatchCham66 c1 d1 2>&1 | grep -v Picked; java -cp $A:. PatchCham66 c2 d2 2>&1 | grep -v Picked
javac --release 8 -g -nowarn -cp d1:/tmp/b66/goc.jar:/tmp/b66/cls:/tmp/hd/native/lib/out -d /tmp/b66/cls /tmp/hd/Scripts/avatar/farmfx/KeyTap.java 2>&1 | grep -v "Picked\|warning\|Note"
cp /tmp/b66/cls/KeyTap*.class d1/
sed "s#-cp /tmp/b66/goc.jar#-cp /tmp/t276/pt/d2:/tmp/b66/goc.jar#" /tmp/b66/j/lam.sh > /tmp/b66/j/lam_c.sh; chmod +x /tmp/b66/j/lam_c.sh; /tmp/b66/j/lam_c.sh /tmp/hd/Scripts/avatar/farmfx d2 KeyTap 2>&1 | grep -v "PatchH2\|Exception"
(cd d1 && zip -q /tmp/b66/Avatar258.jar main/a.class KeyTap*.class); (cd d2 && zip -q /tmp/b66/j/Avatar250-ban66.jar main/a.class KeyTap*.class); find d1 d2 -name "*.class" | tr '\n' ' '
