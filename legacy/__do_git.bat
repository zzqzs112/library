@echo off
cd /d "D:\yy\C++\大作业\大作业\mylibrary"
echo === git add === > __result.txt 2>&1
git add -A >> __result.txt 2>&1
echo === git status === >> __result.txt 2>&1
git status >> __result.txt 2>&1
echo === git commit === >> __result.txt 2>&1
git commit -m "添加图书管理系统完整源码" >> __result.txt 2>&1
echo === git push === >> __result.txt 2>&1
git push -u origin main >> __result.txt 2>&1
echo === DONE === >> __result.txt 2>&1
