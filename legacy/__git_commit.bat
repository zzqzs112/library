cd /d "D:\yy\C++\大作业\大作业\mylibrary"
git add -A
git status > git_status.txt 2>&1
git --no-pager log --oneline -5 >> git_status.txt 2>&1
